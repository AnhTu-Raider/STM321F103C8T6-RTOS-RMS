/*
 * MPU6500.c
 *
 *  Created on: Jan 1, 2026
 *      Author: Admin
 */
#include <MPU6500.h>
#include "stm32f1xx_hal.h"
#include "math.h"
#include <stdio.h>
#include "i2c_lcd.h"

/*
 * Check trạng thái của MPU nếu có lỗi
 */
uint8_t MPU6500_WhoAmI(I2C_HandleTypeDef *hi2c)
{
    uint8_t reg = 0x75;
    uint8_t data = 0;

    HAL_I2C_Master_Transmit(hi2c, MPU6500_ADDR, &reg, 1, 100);
    HAL_I2C_Master_Receive(hi2c, MPU6500_ADDR, &data, 1, 100);

    return data;
}

/*
 * Khởi tạo MPU6500
 */
/*
 * Khởi tạo MPU6500
 */
void MPU6500_Init(I2C_HandleTypeDef *hi2c)
{
    uint8_t data[2];

    // Wake up
    data[0] = 0x6B;
    data[1] = 0x00;
    HAL_I2C_Master_Transmit(hi2c, MPU6500_ADDR, data, 2, 100);

    // Gyro ±250 dps
    data[0] = 0x1B;
    data[1] = 0x00;
    HAL_I2C_Master_Transmit(hi2c, MPU6500_ADDR, data, 2, 100);

    // Accel ±2g
    data[0] = 0x1C;
    data[1] = 0x00;
    HAL_I2C_Master_Transmit(hi2c, MPU6500_ADDR, data, 2, 100);
}
/*
 * Đọc vận giá trị thô gia tốc của MPU6500
 */
void MPU6500_AccelRead(I2C_HandleTypeDef *hi2c, MPU6500_Raw *acc)
{
    uint8_t reg = 0x3B;

    HAL_I2C_Master_Transmit(hi2c, MPU6500_ADDR, &reg, 1, 100);

}

/*
 * Đọc gía trị thôi về Gyro
 */
void MPU6500_GyroRead(I2C_HandleTypeDef *hi2c, MPU6500_Raw *data){
	uint8_t buf[14]; // Buffer chứa Accel(6) + Temp(2) + Gyro(6)

	    // Đọc trực tiếp 14 bytes (không cần gửi lại địa chỉ thanh ghi nếu đã gửi ở hàm trên)
	    HAL_I2C_Master_Receive(hi2c, MPU6500_ADDR, buf, 14, 100);

	    // --- Xử lý Accel (Byte 0-5) ---
	    data->ax = (int16_t)((buf[0] << 8) | buf[1]);
	    data->ay = (int16_t)((buf[2] << 8) | buf[3]);
	    data->az = (int16_t)((buf[4] << 8) | buf[5]);

	    // --- Bỏ qua Temp (Byte 6-7) hoặc đọc nếu cần ---
	    // int16_t temp = (buf[6] << 8) | buf[7];

	    // --- Xử lý Gyro (Byte 8-13) ---
	    data->gx = (int16_t)((buf[8] << 8) | buf[9]);
	    data->gy = (int16_t)((buf[10] << 8) | buf[11]);
	    data->gz = (int16_t)((buf[12] << 8) | buf[13]);
}


/*
 * Đọc gía trị thôi về Gyro
 */


void MPU6500_Process_Data(MPU6500_Data_t *mpu)
{
    /* ===============================
     * 1. RAW → ĐƠN VỊ THỰC
     * =============================== */
    mpu->Pros_Data.ax = mpu->RawData.ax / ACCEL_SCALE;
    mpu->Pros_Data.ay = mpu->RawData.ay / ACCEL_SCALE;
    mpu->Pros_Data.az = mpu->RawData.az / ACCEL_SCALE;

    mpu->Pros_Data.gx = mpu->RawData.gx / GYRO_SCALE;
    mpu->Pros_Data.gy = mpu->RawData.gy / GYRO_SCALE;
    mpu->Pros_Data.gz = mpu->RawData.gz / GYRO_SCALE;

    /* ===============================
     * 2. TÍNH GÓC PITCH / ROLL (ACCEL)
     * =============================== */
    mpu->Pros_Data.roll =
        atan2(mpu->Pros_Data.ay, mpu->Pros_Data.az) * 180.0f / M_PI;

    mpu->Pros_Data.pitch =
        atan2(-mpu->Pros_Data.ax,
              sqrt(mpu->Pros_Data.ay * mpu->Pros_Data.ay +
                   mpu->Pros_Data.az * mpu->Pros_Data.az))
        * 180.0f / M_PI;

    /* ===============================
     * 3. LOẠI BỎ TRỌNG LỰC
     * =============================== */
    float pitch_rad = mpu->Pros_Data.pitch * M_PI / 180.0f;
    float roll_rad  = mpu->Pros_Data.roll  * M_PI / 180.0f;

    float ax_lin = mpu->Pros_Data.ax - sin(pitch_rad);
    float ay_lin = mpu->Pros_Data.ay + sin(roll_rad);
    float az_lin = mpu->Pros_Data.az - cos(pitch_rad) * cos(roll_rad);

    /* ===============================
     * 4. g → m/s²
     * =============================== */
    mpu->Pros_Data.ax = ax_lin * GRAVITY;
    mpu->Pros_Data.ay = ay_lin * GRAVITY;
    mpu->Pros_Data.az = az_lin * GRAVITY;
}

/*
 * Hiển thị lên LCD
 */
void MPU_Task_Display(MPU6500_Data_t *mpu, I2C_HandleTypeDef *hi2c)
{
    char buf[16];

    float accel = sqrt(
        mpu->Pros_Data.ax * mpu->Pros_Data.ax +
        mpu->Pros_Data.ay * mpu->Pros_Data.ay +
        mpu->Pros_Data.az * mpu->Pros_Data.az
    );
    sprintf(buf, "Acc:%6.3f m/s2", accel);

    lcd_gotoxy(hi2c, 0, 1);
    lcd_puts(hi2c, buf);
}


 // -----  Function Array cho MPU  ----------//
void MPU_Task_ReadAccel(MPU6500_Data_t *mpu, I2C_HandleTypeDef *hi2c)
{
    MPU6500_AccelRead(hi2c, &mpu->RawData);
}

void MPU_Task_ReadGyro(MPU6500_Data_t *mpu, I2C_HandleTypeDef *hi2c)
{
    MPU6500_GyroRead(hi2c, &mpu->RawData);
}

void MPU_Task_Process(MPU6500_Data_t *mpu, I2C_HandleTypeDef *hi2c)
{
    MPU6500_Process_Data(mpu);
}

/*
 * Function Array cho MPU xử lý khi chia nhỏ task
 */
MPU_Task_t MPU_Task_Table[] =
{
    MPU_Task_ReadAccel,
    MPU_Task_ReadGyro,
    MPU_Task_Process,
    MPU_Task_Display
};


const uint8_t MPU_TASK_COUNT =
    sizeof(MPU_Task_Table) / sizeof(MPU_Task_Table[0]);

// Xử lý full task
void mpu6500_active (MPU6500_Data_t *mpu, I2C_HandleTypeDef *hi2c){
	for(int i=0;i<3;i++){
	  MPU_Task_Table[i](mpu, hi2c);
	}
}
