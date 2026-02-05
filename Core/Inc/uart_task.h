/*
 * uart_task.h
 *
 *  Created on: Feb 4, 2026
 *      Author: Admin
 */

#ifndef INC_UART_TASK_H_
#define INC_UART_TASK_H_
#include "main.h"
#include <string.h>
#include "cmsis_os.h"

void UART_Parse(uint8_t *buf,
                TaskInfo_t *tasks,
                uint32_t *system_nx_tim);

#endif /* INC_UART_TASK_H_ */
