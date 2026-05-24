#include "can_bus.h"

extern CAN_HandleTypeDef hcan;

void CAN_SendBatteryData(uint16_t c1,
                         uint16_t c2,
                         uint16_t c3,
                         float temp,
                         float soc)
{
    CAN_TxHeaderTypeDef txHeader;
    uint8_t data[8];
    uint32_t mailbox;

    txHeader.StdId = 0x100;
    txHeader.IDE = CAN_ID_STD;
    txHeader.RTR = CAN_RTR_DATA;
    txHeader.DLC = 8;

    data[0] = c1 >> 8;
    data[1] = c1;

    data[2] = c2 >> 8;
    data[3] = c2;

    data[4] = c3 >> 8;
    data[5] = c3;

    data[6] = (uint8_t)temp;
    data[7] = (uint8_t)soc;

    HAL_CAN_AddTxMessage(&hcan, &txHeader, data, &mailbox);
}
