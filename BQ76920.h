#ifndef BQ76920_H
#define BQ76920_H

#include "stm32f1xx_hal.h"
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ====================== 用户可配置参数 ====================== */
#define BQ76920_ADDR            0x08U        // I2C 7位地址（默认）
#define BQ_SENSE_RESISTOR_mOhm  1.0f         // 采样电阻（毫欧），请根据硬件修改！
#define NTC_PULLUP_RES          10000.0f     // NTC 上拉电阻（Ω）
#define NTC_R25                 10000.0f     // NTC 25℃ 阻值（Ω）
#define NTC_B_VALUE             3950.0f      // NTC B 值（常见 3950/3435 等）

/* ====================== 寄存器地址 ====================== */
#define BQ_REG_SYS_STAT         0x00
#define BQ_REG_SYS_CTRL         0x01         // SYS_CTRL1 + SYS_CTRL2 合并使用
#define BQ_REG_ADC_EN           0x04         // ADC 使能寄存器
#define BQ_REG_OV_CTRL          0x06
#define BQ_REG_UV_CTRL          0x07
#define BQ_REG_ALERT_STATUS     0x08

#define BQ_REG_VC1_HI           0x0C         // VC1 ~ VC3
#define BQ_REG_CC_HI            0x2A
#define BQ_REG_CC_LO            0x2B
#define BQ_REG_TS1_HI           0x2C         // TS1 温度通道
#define BQ_REG_TS1_LO           0x2D

#define BQ_REG_ADC_GAIN1        0x50         // 工厂校准寄存器
#define BQ_REG_ADC_OFFSET       0x51

/* 函数声明 */
void     BQ76920_Init(void);
uint8_t  BQ_ReadReg(uint8_t reg);
void     BQ_WriteReg(uint8_t reg, uint8_t data);

uint16_t BQ76920_ReadCellVoltageRaw(uint8_t cell);   // 原始值
float    BQ76920_ReadCellVoltage(uint8_t cell);   // 校准后 mV（推荐）

int16_t  BQ76920_ReadCurrentRaw(void);
float    BQ76920_ReadCurrent_mA(void);
float    BQ76920_ReadCurrent_A(void);

float    BQ76920_ReadTemperature(void);              // NTC 温度（℃）

#ifdef __cplusplus
}
#endif

#endif /* BQ76920_H */
