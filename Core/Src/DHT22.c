/*
 * Sensor_read.c
 *
 *  Created on: Dec 19, 2025
 *      Author: Kamen Rider Remz Physisiam Abyssal
 */

#include <DHT22.h>
#include "stm32f1xx_hal.h"
#include <stdio.h>
#include <stdint.h>
#include "i2c_lcd.h"

void microDelay(TIM_HandleTypeDef *htim1,uint32_t delay)
{

	  __HAL_TIM_SET_COUNTER(htim1, 0);
	  while (__HAL_TIM_GET_COUNTER(htim1) < delay);
}


// SENSOR READ CODE
/*
 * Chuyển DHT22 sang chế độ đọc dữ liệu
 * B1. Setup chân output
 * B2. Gửi tín hiệu cho DHT22
 * B3. Chuyển sang chân input
 * B4. Trả về trạng thái sẵn sàng để đọc dữ liệu
 */

uint8_t DHT22_Start (TIM_HandleTypeDef *htim)
{
  uint8_t Response = 0;
  uint32_t pMillis, cMillis;
  GPIO_InitTypeDef GPIO_InitStructPrivate = {0};
  GPIO_InitStructPrivate.Pin = DHT22_PIN;
  GPIO_InitStructPrivate.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStructPrivate.Speed = GPIO_SPEED_FREQ_LOW;
  GPIO_InitStructPrivate.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(DHT22_PORT, &GPIO_InitStructPrivate); // set the pin as output
  HAL_GPIO_WritePin (DHT22_PORT, DHT22_PIN, 0);   // pull the pin low
  microDelay (htim,1300);   // wait for 1300us
  HAL_GPIO_WritePin (DHT22_PORT, DHT22_PIN, 1);   // pull the pin high
  microDelay (htim,30);   // wait for 30us
  GPIO_InitStructPrivate.Mode = GPIO_MODE_INPUT;
  GPIO_InitStructPrivate.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(DHT22_PORT, &GPIO_InitStructPrivate); // set the pin as input
  microDelay (htim,40);
  if (!(HAL_GPIO_ReadPin (DHT22_PORT, DHT22_PIN)))
  {
    microDelay (htim,80);
    if ((HAL_GPIO_ReadPin (DHT22_PORT, DHT22_PIN))) Response = 1; // trả về 1 nếu thành công
  }
  pMillis = HAL_GetTick();
  cMillis = HAL_GetTick();
  while ((HAL_GPIO_ReadPin (DHT22_PORT, DHT22_PIN)) && pMillis + 2 > cMillis)// cho 2ms để timout
  {
    cMillis = HAL_GetTick();
  }
  return Response;
}

/*
 * Đọc từng byte dữ liệu của DHT22
 */
uint8_t DHT22_Read (TIM_HandleTypeDef *tim)
{
  uint8_t b=0;
  uint32_t pMillis, cMillis;

  for (uint8_t a=0;a<8;a++)
  {
    pMillis = HAL_GetTick();
    cMillis = HAL_GetTick();
    while (!(HAL_GPIO_ReadPin (DHT22_PORT, DHT22_PIN)) && pMillis + 2 > cMillis)
    {  // wait for the pin to go high
      cMillis = HAL_GetTick();
    }
    microDelay (tim,40);   // wait for 40 us
    if (!(HAL_GPIO_ReadPin (DHT22_PORT, DHT22_PIN)))   // if the pin is low
      b&= ~(1<<(7-a));
    else
      b|= (1<<(7-a));
    pMillis = HAL_GetTick();
    cMillis = HAL_GetTick();
    while ((HAL_GPIO_ReadPin (DHT22_PORT, DHT22_PIN)) && pMillis + 2 > cMillis)
    {  // wait for the pin to go low
      cMillis = HAL_GetTick();
    }
  }
  return b; //Trả về 1 byte dữ liệu đọc được
}

/*
 * Đọc tín hiệu gửi từ DHT22
 */


int DHT22_Get_Data(TIM_HandleTypeDef *tim, dht22_data_t *dht){
	uint8_t SUM;
	uint8_t RH1, RH2, TC1, TC2;
	if(DHT22_Start(tim)){
	       RH1 = DHT22_Read(tim); // First 8bits of humidity
	       RH2 = DHT22_Read(tim); // Second 8bits of humidity
	       TC1 = DHT22_Read(tim); // First 8bits of Celsius
	       TC2 = DHT22_Read(tim); // Second 8bits of Celsius
	       SUM = DHT22_Read(tim); // Check sum
	}
	  uint8_t CHECK = RH1 + RH2 +TC1 +TC2;
	        if (CHECK == SUM){
	        	dht->RH1=RH1;
	        	dht->RH2=RH2;
	        	dht->TC1=TC1;
	        	dht->TC2=TC2;
	        	return 2;
	        }
	        return 1;
}
/*
 * Xử lý dữ liệu gửi từ DHT22
 */
void DHT22_Processing(dht22_data_t *dht){
	uint16_t rawhumid= dht->RH1;
	uint16_t rawtemp=dht->TC1;
	rawtemp = (rawtemp << 8) | dht->TC2;
	rawhumid= (rawhumid << 8) | dht->RH2;
	dht->data.RH = rawhumid / 10.0;
	if(rawtemp &0x8000){
		rawtemp &= 0x7FFF;
		dht->data.tCelsius = -(rawtemp / 10.0);
	}
	else{
		dht->data.tCelsius = rawtemp / 10.0;
	}
}

/*
 * Hiển thị lên LCD
 */
void DHT22_Display(dht22_data_t dht, I2C_HandleTypeDef *hi2c){
	char dht_display[16];
	sprintf(dht_display,"T=%.1f C H=%.1f%% ",dht.data.tCelsius,dht.data.RH);
	lcd_gotoxy(hi2c, 0, 0);
	lcd_puts(hi2c, dht_display);
}
/*
 * State machine cho dht22
 */
void DHT22_State_Machine(TIM_HandleTypeDef *tim, dht22_data_t *dht, I2C_HandleTypeDef *hi2c){
	switch(dht->DHT22_State){
	case Idle:{
		dht->DHT22_State=Start_Reading;
		break;
	}
	case Start_Reading:{
		dht->DHT22_State=DHT22_Get_Data(tim, dht);
		break;
	}
	case Processing:{
		DHT22_Processing(dht);
		dht->DHT22_State=Display;
		break;
	}
	case Display:{
		DHT22_Display(*dht, hi2c);
		dht->DHT22_State=Idle;
		break;
	}
	}
}

void DHT22_init(TIM_HandleTypeDef *tim, dht22_data_t *dht, I2C_HandleTypeDef *hi2c){
	dht->DHT22_State=Idle;
	for(int i=0;i<3;i++){
		DHT22_State_Machine(tim, dht, hi2c);
	}
	dht->DHT22_State=Idle;
}
