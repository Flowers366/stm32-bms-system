#ifndef __CAN_BUS_H
#define __CAN_BUS_H

#include "stm32f1xx_hal.h"

void CAN_SendBatteryData(uint16_t c1,
                         uint16_t c2,
                         uint16_t c3,
                         float temp,
                         float soc);

#endif
