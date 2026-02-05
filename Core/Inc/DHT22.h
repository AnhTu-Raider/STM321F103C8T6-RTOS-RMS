/*
 * Sensor_read.h
 *
 *  Created on: Dec 19, 2025
 *      Author: Kamen Rider Remz Esprim Noise
 */

#ifndef DHT22_H_
#define DHT22_H_
#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"
#include "stm32f1xx_hal.h"
#include <stdint.h>

#define DHT22_PORT GPIOA
#define DHT22_PIN GPIO_PIN_1



/* Extern variables - THÊM VÀO */
typedef enum{
	Idle,
	Start_Reading,
	Processing,
	Display,
}dht22_state;

typedef struct{
	float tCelsius; // Chuyển nhiệt độ sang số thập phân
	float RH; // Chuyển độ ẩm sang số thập phân
}dht22_processed_data;
typedef struct{
	uint8_t TC1, TC2; // 2 byte nhiệt độ
	uint8_t RH1, RH2; // 2 byte độ ẩm
	dht22_state DHT22_State;
	dht22_processed_data data;
}dht22_data_t;

/* Function Prototypes */
void microDelay(TIM_HandleTypeDef *htim1,uint32_t delay);
uint8_t DHT22_Start (TIM_HandleTypeDef *htim);
uint8_t DHT22_Read (TIM_HandleTypeDef *tim);
int DHT22_Get_Data(TIM_HandleTypeDef *tim, dht22_data_t *dht);
void DHT22_Processing(dht22_data_t *dht22);
void DHT22_Display(dht22_data_t dht, I2C_HandleTypeDef *hi2c);
void DHT22_State_Machine(TIM_HandleTypeDef *tim, dht22_data_t *dht, I2C_HandleTypeDef *hi2c);
void DHT22_init(TIM_HandleTypeDef *tim, dht22_data_t *dht, I2C_HandleTypeDef *hi2c);



#ifdef __cplusplus
}
#endif
#endif /* SENSOR_READ_H_ */
