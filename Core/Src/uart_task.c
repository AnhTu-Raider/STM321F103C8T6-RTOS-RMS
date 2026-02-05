/*
 * uart_task.c
 *
 *  Created on: Feb 4, 2026
 *      Author: Admin
 */
#include "main.h"
#include <string.h>
#include "cmsis_os.h"
/* ===== Private helpers ===== */
static uint32_t parse_uint(char *s)
{
    uint32_t v = 0;
    while (*s >= '0' && *s <= '9')
    {
        v = v * 10 + (*s - '0');
        s++;
    }
    return v;
}

static int task_id(char c)
{
    if (c == 'T') return 0;
    if (c == 'H') return 1;
    if (c == 'M') return 2;
    return -1;
}

void UART_Parse(uint8_t *buf,
                TaskInfo_t *tasks,
                uint32_t *system_nx_tim)
{
    char *p = strtok((char*)buf, "|");

    while (p != NULL)
    {
        // A2500
        if (p[0] == 'A')
        {
            *system_nx_tim = parse_uint(&p[1]);
        }
        else
        {
            int id = task_id(p[0]);
            if (id < 0) {
                p = strtok(NULL, "|");
                continue;
            }

            char *q = p + 1;
            while (*q)
            {
                if (*q == 'D') {
                    tasks[id].deadline_ms = parse_uint(q + 1);
                }
                else if (*q == 'P') {
                    tasks[id].period_ms = parse_uint(q + 1);
                }
                q++;
            }
        }
        p = strtok(NULL, "|");
    }
}



/*Code xử ký ban tin uart
 * ban tin gồm tên mã của task T là task1, H là task 2, M là task3, A là chu kì hệ thống
 * mỗi bản tin thiết bị có các thông số được truyền vào là: mã D là Deadline, P là chu kì lặp lại
 * mỗi thông số có tối đa 5 chữ số 1 byte
 * nếu là A theo sau luôn là thông số, các thông số thiết bị cách nhau bởi |
 * VD bản tin: A2500|TD1500P2500|HP120D12|MD2500P2700:
 * dấu : là kí tự kết thúc chuỗi
 * Code thành các hàm xử lý và lưu vào struct trên và biến system_nx_tim
 */


