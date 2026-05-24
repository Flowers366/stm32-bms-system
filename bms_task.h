/* bms_task.h */
#ifndef __BMS_TASK_H
#define __BMS_TASK_H

#include <stdint.h>

/* ====================== 函数声明 ====================== */
void BMS_Task_Init(void);
void BMS_Task(void);

/* 如果你以后需要其他外部函数，也可以在这里声明 */
extern void CAN_SendBatteryData(uint16_t c1, uint16_t c2, uint16_t c3, float temp, float soc);

#endif /* __BMS_TASK_H */
