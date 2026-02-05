/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "i2c_lcd.h"
#include "DHT22.h"
#include "MPU6500.h"
#include "string.h"
#include "stdbool.h"
#include "stdio.h"
#include  "uart_task.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/*
 * Khai Báo struct lưu các thông số thời gian  từng task
 * 0: Task Đo nhiệt độ
 * 1: Task đo độ ẩm
 * 2: Task đọc MPU
 */
TaskInfo_t Tasks[3];
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
uint8_t rxByte;
uint8_t rxbuffer[64];//Nhận bản tin
uint8_t rxIndex = 0;

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c2;

TIM_HandleTypeDef htim2;

UART_HandleTypeDef huart1;
DMA_HandleTypeDef hdma_usart1_rx;

osThreadId TemperatureTaskHandle;
osThreadId UART_TaskHandle;
osThreadId HumidTaskHandle;
osThreadId MPUTaskHandle;
osMutexId i2cMutesHandle;
osMutexId TXMutex02Handle;
osSemaphoreId rxUARTHandle;
osSemaphoreId txSem02Handle;
osSemaphoreId i2cSem03Handle;
/* USER CODE BEGIN PV */
dht22_data_t dht;
MPU6500_Data_t mpu;

uint8_t Data[100];//Nhận bản tin UART

typedef enum{
	TEMPERATURE=1, Humid, MPU,UART,
}taskin;
taskin TaskIN;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_I2C2_Init(void);
static void MX_TIM2_Init(void);
void Temperature_Task(void const * argument);
void RX_UARTTask(void const * argument);
void Humid_Task(void const * argument);
void MpuTask04(void const * argument);

/* USER CODE BEGIN PFP */


// ... Các hàm khác giữ nguyên ...
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
int _write(int fd, char * ptr, int len) {
    // fd: File Descriptor (thường là 1 cho stdout, 2 cho stderr).
    // ptr: Con trỏ chứa chuỗi dữ liệu cần in.
    // len: Độ dài dữ liệu cần in.

    // Gửi dữ liệu qua UART1
    HAL_UART_Transmit(&huart1, (uint8_t *) ptr, len, HAL_MAX_DELAY);

    return len; // Trả về số byte đã ghi thành công
}


void RMS_Update_Priorities(void) {
    // 1. Khởi tạo mảng con trỏ trỏ đến danh sách Task gốc
    // Mục đích: Sắp xếp trên mảng này không làm ảnh hưởng thứ tự mảng Tasks[] thật
    TaskInfo_t *sorted_ptrs[3];
    sorted_ptrs[0] = &Tasks[0]; // Temperature
    sorted_ptrs[1] = &Tasks[1]; // Humid
    sorted_ptrs[2] = &Tasks[2]; // MPU

    // 2. Thuật toán Bubble Sort để sắp xếp mảng CON TRỎ theo Period tăng dần
    // (Task nào chạy nhanh nhất sẽ nổi lên đầu mảng sorted_ptrs)
    for (int i = 0; i < 2; i++) {
        for (int j = 0; j < 2 - i; j++) {
            // So sánh chu kỳ: Nếu Task sau chạy nhanh hơn Task trước -> Đổi chỗ
            if (sorted_ptrs[j]->period_ms > sorted_ptrs[j+1]->period_ms) {
                TaskInfo_t *temp = sorted_ptrs[j];
                sorted_ptrs[j] = sorted_ptrs[j+1];
                sorted_ptrs[j+1] = temp;
            }
        }
    }

    // 3. Gán Priority thực tế cho hệ điều hành (CMSIS-RTOS v1)
    // sorted_ptrs[0]: Chu kỳ nhỏ nhất -> Priority CAO NHẤT (trong nhóm này)
    // sorted_ptrs[1]: Chu kỳ trung bình -> Priority VỪA
    // sorted_ptrs[2]: Chu kỳ lớn nhất -> Priority THẤP NHẤT

    // Lưu ý: Chỉ set priority nếu Task ID hợp lệ (đã được tạo)
    if(sorted_ptrs[0]->id != NULL)
        osThreadSetPriority(sorted_ptrs[0]->id,1);      // Mức cao nhất

    if(sorted_ptrs[1]->id != NULL)
        osThreadSetPriority(sorted_ptrs[1]->id,0); // Mức trung bình

    if(sorted_ptrs[2]->id != NULL)
        osThreadSetPriority(sorted_ptrs[2]->id,-1);         // Mức thấp nhất


}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_USART1_UART_Init();
  MX_I2C2_Init();
  MX_TIM2_Init();
  /* USER CODE BEGIN 2 */
  HAL_TIM_Base_Start(&htim2);


  // Khởi tạo Ngoại vi
  DHT22_init(&htim2, &dht, &hi2c2);
  lcd_init(&hi2c2);
  MPU6500_Init(&hi2c2);


  /* USER CODE END 2 */

  /* Create the mutex(es) */
  /* definition and creation of i2cMutes */
  osMutexDef(i2cMutes);
  i2cMutesHandle = osMutexCreate(osMutex(i2cMutes));

  /* definition and creation of TXMutex02 */
  osMutexDef(TXMutex02);
  TXMutex02Handle = osMutexCreate(osMutex(TXMutex02));

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* Create the semaphores(s) */
  /* definition and creation of rxUART */
  osSemaphoreDef(rxUART);
  rxUARTHandle = osSemaphoreCreate(osSemaphore(rxUART), 1);

  /* definition and creation of txSem02 */
  osSemaphoreDef(txSem02);
  txSem02Handle = osSemaphoreCreate(osSemaphore(txSem02), 1);

  /* definition and creation of i2cSem03 */
  osSemaphoreDef(i2cSem03);
  i2cSem03Handle = osSemaphoreCreate(osSemaphore(i2cSem03), 1);

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* definition and creation of TemperatureTask */
  osThreadDef(TemperatureTask, Temperature_Task, osPriorityBelowNormal, 0, 512);
  TemperatureTaskHandle = osThreadCreate(osThread(TemperatureTask), NULL);

  /* definition and creation of UART_Task */
  osThreadDef(UART_Task, RX_UARTTask, osPriorityHigh, 0, 256);
  UART_TaskHandle = osThreadCreate(osThread(UART_Task), NULL);

  /* definition and creation of HumidTask */
  osThreadDef(HumidTask, Humid_Task, osPriorityNormal, 0, 512);
  HumidTaskHandle = osThreadCreate(osThread(HumidTask), NULL);

  /* definition and creation of MPUTask */
  osThreadDef(MPUTask, MpuTask04, osPriorityAboveNormal, 0, 512);
  MPUTaskHandle = osThreadCreate(osThread(MPUTask), NULL);

  /* USER CODE BEGIN RTOS_THREADS */
	// Khởi tạo thông tin ban đầu
	//Đo nhiệt độ
	  Tasks[0].id = TemperatureTaskHandle;
	  Tasks[0].period_ms = 2700;
	  Tasks[0].deadline_ms = 200;
//	  Tasks[0].execution_ms=

	  //Đo Độ ẩm
	  Tasks[1].id = HumidTaskHandle;
	  Tasks[1].period_ms = 2200;
	  Tasks[1].deadline_ms = 400;
//	  Tasks[1].execution_ms=

	  //MPU TASK
	  Tasks[2].id =MPUTaskHandle;
	  Tasks[2].period_ms = 1700;
	  Tasks[2].deadline_ms = 900;
//	  Tasks[2].execution_ms=

//	  // Xếp lại Task
	  RMS_Update_Priorities();



  /* USER CODE END RTOS_THREADS */

  /* Start scheduler */
  osKernelStart();

  /* We should never get here as control is now taken by the scheduler */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */


  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief I2C2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C2_Init(void)
{

  /* USER CODE BEGIN I2C2_Init 0 */

  /* USER CODE END I2C2_Init 0 */

  /* USER CODE BEGIN I2C2_Init 1 */

  /* USER CODE END I2C2_Init 1 */
  hi2c2.Instance = I2C2;
  hi2c2.Init.ClockSpeed = 100000;
  hi2c2.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c2.Init.OwnAddress1 = 0;
  hi2c2.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c2.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c2.Init.OwnAddress2 = 0;
  hi2c2.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c2.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C2_Init 2 */

  /* USER CODE END I2C2_Init 2 */

}

/**
  * @brief TIM2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM2_Init(void)
{

  /* USER CODE BEGIN TIM2_Init 0 */

  /* USER CODE END TIM2_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM2_Init 1 */

  /* USER CODE END TIM2_Init 1 */
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 71;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 65535;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM2_Init 2 */

  /* USER CODE END TIM2_Init 2 */

}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}

/**
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA1_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA1_Channel5_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel5_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel5_IRQn);

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1, GPIO_PIN_RESET);

  /*Configure GPIO pin : PA1 */
  GPIO_InitStruct.Pin = GPIO_PIN_1;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1)
    {
        rxbuffer[rxIndex++] = rxByte;

        if (rxByte == ':' || rxIndex >= sizeof(rxbuffer)-1)
        {
            rxbuffer[rxIndex] = 0;
            rxIndex = 0;
            osSemaphoreRelease(rxUARTHandle);
        }

        HAL_UART_Receive_IT(&huart1, &rxByte, 1);
    }
}


/* Hàm hiển thị thông tin chi tiết của 1 Task */
void Print_Task_Info(int index, const char* name) {
    printf("--- %s (Task %d) ---\r\n", name, index);
    printf("   Period:   %lu ms\r\n", Tasks[index].period_ms);
    printf("   Deadline: %lu ms\r\n", Tasks[index].deadline_ms);
    printf("   Cost (C): %lu ms\r\n", Tasks[index].execution_ms/12); // Giá trị giả định hoặc đo được
    printf("   Priority: %d\r\n", (Tasks[index].id != NULL) ? osThreadGetPriority(Tasks[index].id) : -1);
}

/* Hàm in toàn bộ cấu hình hệ thống ra màn hình */
void Print_System_Settings(void) {
    printf("\r\n\r\n/================ SYSTEM CONFIGURATION ================/\r\n");
    Print_Task_Info(0, "Temperature Task");
    Print_Task_Info(1, "Humid Task");
    Print_Task_Info(2, "MPU Task");
    printf("/======================================================/\r\n\r\n");
}

/* USER CODE END 4 */

/* USER CODE BEGIN Header_Temperature_Task */
/**
  * @brief  Function implementing the TemperatureTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_Temperature_Task */
void Temperature_Task(void const * argument)
{
  /* USER CODE BEGIN 5 */
	// Khởi tạo điểm mốc thời gian ban đầu
	  uint32_t PreviousWakeTime = osKernelSysTick();
	  uint32_t start_tick, end_tick;

	  for(;;)
	  {
	      // 1. Ghi nhận thời điểm bắt đầu thực thi
	      // In thông báo Start (Dùng Mutex UART để tránh xung đột)
	      osMutexWait(TXMutex02Handle, osWaitForever);
	      printf("----Temperature Task Start----\r\n");
	      printf("Priority: %d\r\n",osThreadGetPriority(Tasks[0].id));
	      osMutexRelease(TXMutex02Handle);

	      TaskIN=TEMPERATURE;
	      // 2. Thực hiện công việc chính (Đọc cảm biến)
	      start_tick = osKernelSysTick();

	      DHT22_Get_Data(&htim2, &dht);
	      DHT22_Processing(&dht);
	      osMutexWait(i2cMutesHandle, osWaitForever);
	      DHT22_Display(dht, &hi2c2);
	      osMutexRelease(i2cMutesHandle);


	      // 3. Tính toán thời gian thực thi
	      end_tick = osKernelSysTick();
	      Tasks[0].execution_ms = end_tick - start_tick; // Lưu vào struct để theo dõi

	      // 4.In ra màn hình kết quả đo và thông báo
//  	      osMutexWait(TXMutex02Handle, osWaitForever);
//  	      if (Tasks[0].execution_ms > Tasks[0].deadline_ms) {
//  	          printf("[DEADLINE MISS] Task \r\n");
//  	      }
//  	      else{
	  	      printf("[DHT22 Data] Temperature %.2f C \r\n",dht.data.tCelsius);
	  	      printf("Task End. Period Time: %lu ms\r\n\r\n", Tasks[0].period_ms);
//  	      }
  	      osMutexRelease(TXMutex02Handle);

  	    osDelayUntil(&PreviousWakeTime, Tasks[0].period_ms);
	  }
  /* USER CODE END 5 */
}

/* USER CODE BEGIN Header_RX_UARTTask */
/**
* @brief Function implementing the UART_Task thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_RX_UARTTask */
void RX_UARTTask(void const * argument)
{
  /* USER CODE BEGIN RX_UARTTask */
	HAL_UART_Receive_IT(&huart1, &rxByte, 1);
	uint32_t system_nx_tim;
  /* Infinite loop */
  for(;;)
  {
	  osSemaphoreWait(rxUARTHandle, osWaitForever);
	  //Xử lý bản tin UART
	  TaskIN=UART;
	  //In ra màn hình thứ tự ưu tiên của Task
	  UART_Parse(rxbuffer, Tasks, &system_nx_tim);
	  RMS_Update_Priorities();
	  Print_System_Settings();
	  HAL_UART_Receive_IT(&huart1, &rxByte, 1);
    osDelay(1);
  }
  /* USER CODE END RX_UARTTask */
}

/* USER CODE BEGIN Header_Humid_Task */
/**
* @brief Function implementing the HumidTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_Humid_Task */
void Humid_Task(void const * argument)
{
  /* USER CODE BEGIN Humid_Task */
	  uint32_t PreviousWakeTime = osKernelSysTick();
	  uint32_t start_tick, end_tick;
  /* Infinite loop */
  for(;;)
  {
	  // 1. Ghi nhận thời điểm bắt đầu thực thi
	  	      // In thông báo Start (Dùng Mutex UART để tránh xung đột)
	  	      osMutexWait(TXMutex02Handle, osWaitForever);
	  	      printf("----Humid Task Start----\r\n");
	  	    printf("Priority: %d\r\n",osThreadGetPriority(Tasks[1].id));
	  	      osMutexRelease(TXMutex02Handle);

	  	      TaskIN=Humid;
	  	      // 2. Thực hiện công việc chính (Đọc cảm biến)
	  	      start_tick = osKernelSysTick();
		      DHT22_Get_Data(&htim2, &dht);
		      DHT22_Processing(&dht);

	  	    osMutexWait(i2cMutesHandle, osWaitForever);
	  	    DHT22_Display(dht, &hi2c2);
	  	    osMutexRelease(i2cMutesHandle);

	  	      // 3. Tính toán thời gian thực thi
	  	      end_tick = osKernelSysTick();
	  	      Tasks[1].execution_ms = end_tick - start_tick; // Lưu vào struct để theo dõi

	  	      // 4.In ra màn hình kết quả đo và thông báo
	  	      osMutexWait(TXMutex02Handle, osWaitForever);
//	  	      if (Tasks[1].execution_ms > Tasks[1].deadline_ms) {
//	  	          printf("[DEADLINE MISS] Task \r\n");
//	  	      }
//	  	      else{
		  	      printf("[DHT22 Data] Humid %.2f %% \r\n",dht.data.RH);
		  	      printf("Task End. Period Time: %lu ms\r\n\r\n", Tasks[1].period_ms);
//	  	      }
	  	      osMutexRelease(TXMutex02Handle);

	  	      osDelayUntil(&PreviousWakeTime, Tasks[1].period_ms);
  }
  /* USER CODE END Humid_Task */
}

/* USER CODE BEGIN Header_MpuTask04 */
/**
* @brief Function implementing the MPUTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_MpuTask04 */
void MpuTask04(void const * argument)
{
  /* USER CODE BEGIN MpuTask04 */
	  uint32_t PreviousWakeTime = osKernelSysTick();
	  uint32_t start_tick, end_tick;
  /* Infinite loop */
  for(;;)
  {
//	  / 1. Ghi nhận thời điểm bắt đầu thực thi
	  // In thông báo Start (Dùng Mutex UART để tránh xung đột)
      osMutexWait(TXMutex02Handle, osWaitForever);
      printf("--------MPU Task Start-------\r\n");
      printf("Priority: %d \r\n",osThreadGetPriority(Tasks[2].id));
      osMutexRelease(TXMutex02Handle);

      TaskIN=MPU;
      //2. Thực hiện công việc đoc MPU
      start_tick = osKernelSysTick();
      osMutexWait(i2cMutesHandle, osWaitForever);
      MPU6500_AccelRead(&hi2c2, &mpu.RawData);
      MPU6500_GyroRead(&hi2c2, &mpu.RawData);
      osMutexRelease(i2cMutesHandle);

      MPU6500_Process_Data(&mpu);

      osMutexWait(i2cMutesHandle, osWaitForever);
      MPU_Task_Display(&mpu, &hi2c2);
      osMutexRelease(i2cMutesHandle);

	  // 3. Tính toán thời gian thực thi
      end_tick = osKernelSysTick();
      Tasks[2].execution_ms = end_tick - start_tick; // Lưu vào struct để theo dõi

	      // 4.In ra màn hình kết quả đo và thông báo
	      osMutexWait(TXMutex02Handle, osWaitForever);
//	      if (Tasks[2].execution_ms > Tasks[2].deadline_ms) {
//	          printf("[DEADLINE MISS] Task \r\n");
//	      }
//	      else{
  	      printf("[MPU Data] Accel ax= %.3f m/s2, ay= %.3f m/s2, az= %.3f m/s2\r\n",mpu.Pros_Data.ax, mpu.Pros_Data.ay,mpu.Pros_Data.az);
  	    printf("Task End. Period Time: %lu ms\r\n\r\n", Tasks[2].period_ms);
//	      }
	      osMutexRelease(TXMutex02Handle);
	      osDelayUntil(&PreviousWakeTime, Tasks[2].period_ms);
  }
  /* USER CODE END MpuTask04 */
}

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM4 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM4)
  {
    HAL_IncTick();
  }
  /* USER CODE BEGIN Callback 1 */

  /* USER CODE END Callback 1 */
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
