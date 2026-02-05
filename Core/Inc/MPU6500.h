/*
 * MPU6500.h
 *
 *  Created on: Jan 1, 2026
 *      Author: Admin
 */

#ifndef MPU6500_H_
#define MPU6500_H_
#include "main.h"
#include "stm32f1xx_hal.h"


#define MPU6500_ADDR (0x68<<1)

typedef enum{
	MPU6500_start,
	MPU6500_OK,
	MPU6500_Accel_Read,
	MPU6500_Gyro_Read,
	MPU6500_Processing,
}MPU6500_Status;

/*
 * Tạo các struct để lưu kết quả
 */
typedef struct {
    uint16_t ax;
    uint16_t ay;
    uint16_t az;
    uint16_t gx;
    uint16_t gy;
    uint16_t gz;
} MPU6500_Raw;

typedef struct{
	float pitch;
	float roll;
	float ax,ay,az;
	float gx, gy,gz;
}MPU6500_Processed;

typedef struct{
	MPU6500_Raw RawData;
	MPU6500_Processed Pros_Data;
}MPU6500_Data_t;

/*
 * Tạo các hàm số sử dụng
 */
#define ACCEL_SCALE   16384.0f   // ±2g
#define GYRO_SCALE    131.0f     // ±250 dps
#define GRAVITY       9.81f

/*
 * Các Lệnh được sử dụng
 */

uint8_t MPU6500_WhoAmI(I2C_HandleTypeDef *hi2c);

void MPU6500_Init(I2C_HandleTypeDef *hi2c);

void MPU6500_AccelRead(I2C_HandleTypeDef *hi2c, MPU6500_Raw *acc);

void MPU6500_GyroRead(I2C_HandleTypeDef *hi2c, MPU6500_Raw *gyro);

void MPU6500_Process_Data(MPU6500_Data_t *mpu);

void MPU_Task_Display(MPU6500_Data_t *mpu, I2C_HandleTypeDef *hi2c);


/* 👉 Function pointer typedef */
void MPU_Task_ReadAccel(MPU6500_Data_t *mpu, I2C_HandleTypeDef *hi2c);
void MPU_Task_ReadGyro(MPU6500_Data_t *mpu, I2C_HandleTypeDef *hi2c);
void MPU_Task_Process(MPU6500_Data_t *mpu, I2C_HandleTypeDef *hi2c);

typedef void (*MPU_Task_t)(MPU6500_Data_t *mpu,
                           I2C_HandleTypeDef *hi2c);


extern MPU_Task_t MPU_Task_Table[];
extern const uint8_t MPU_TASK_COUNT;


#endif /* MPU6500_H_ */
