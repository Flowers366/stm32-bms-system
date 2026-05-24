#include "bq76920.h"
#include <math.h>

extern I2C_HandleTypeDef hi2c1;

static float adc_gain = 0.381f;     // 默认值，Init 中会读取工厂校准值
static float adc_offset = 50.0f;    // 默认值，Init 中会读取工厂校准值

/* ====================== I2C 底层读写 ====================== */
uint8_t BQ_ReadReg(uint8_t reg)
{
    uint8_t data = 0;
    HAL_StatusTypeDef status;

    status = HAL_I2C_Mem_Read(&hi2c1,
                              (BQ76920_ADDR << 1),
                              reg,
                              I2C_MEMADD_SIZE_8BIT,
                              &data,
                              1,
                              100);

    if (status != HAL_OK)
    {
        printf("BQ_ReadReg(0x%02X) I2C Error!\r\n", reg);
    }
    return data;
}

void BQ_WriteReg(uint8_t reg, uint8_t data)
{
    HAL_StatusTypeDef status;

    status = HAL_I2C_Mem_Write(&hi2c1,
                               (BQ76920_ADDR << 1),
                               reg,
                               I2C_MEMADD_SIZE_8BIT,
                               &data,
                               1,
                               100);

    if (status != HAL_OK)
    {
        printf("BQ_WriteReg(0x%02X) I2C Error!\r\n", reg);
    }
}

/* ====================== 初始化 ====================== */
void BQ76920_Init(void)
{
    /* 1. 清除状态寄存器 */
    BQ_WriteReg(BQ_REG_SYS_STAT, 0x80);     // 写 1 清警报

    /* 2. 使能 ADC（3 节电芯） */
    BQ_WriteReg(BQ_REG_ADC_EN, 0x07);       // VC1~VC3 使能

    /* 3. 启动 ADC + 库仑计 + 保护 */
    BQ_WriteReg(BQ_REG_SYS_CTRL, 0x1F);     // 0x1F = ADC_ON + CC_ON + 保护使能

    /* 4. 读取工厂校准值（ADC Gain & Offset） */
    uint8_t gain1 = BQ_ReadReg(BQ_REG_ADC_GAIN1);
    uint8_t gain2 = BQ_ReadReg(BQ_REG_ADC_GAIN1 + 1);
    uint16_t gain_raw = ((uint16_t)gain1 << 8) | gain2;
    adc_gain = 0.00038147f * gain_raw;      // 官方转换公式

    adc_offset = (float)BQ_ReadReg(BQ_REG_ADC_OFFSET);

    /* 5. 使能过压/欠压检测 */
    BQ_WriteReg(BQ_REG_OV_CTRL, 0x07);
    BQ_WriteReg(BQ_REG_UV_CTRL, 0x07);

    printf("BQ76920 Init OK | Gain=%.5f mV/LSB | Offset=%.1f mV\r\n", adc_gain, adc_offset);
}

/* ====================== 电压读取 ====================== */
uint16_t BQ76920_ReadCellVoltageRaw(uint8_t cell)
{
    if (cell >= 3) return 0;
    uint8_t reg = BQ_REG_VC1_HI + cell * 2;
    uint8_t high = BQ_ReadReg(reg);
    uint8_t low  = BQ_ReadReg(reg + 1);
    return ((uint16_t)high << 8) | low;
}

float BQ76920_ReadCellVoltage(uint8_t cell)
{
    uint16_t raw = BQ76920_ReadCellVoltageRaw(cell);
    return (raw * adc_gain) + adc_offset;   // 校准后真实电压（mV）
}

/* ====================== 电流读取 ====================== */
int16_t BQ76920_ReadCurrentRaw(void)
{
    uint8_t high = BQ_ReadReg(BQ_REG_CC_HI);
    uint8_t low  = BQ_ReadReg(BQ_REG_CC_LO);
    return (int16_t)(((uint16_t)high << 8) | low);
}

float BQ76920_ReadCurrent_mA(void)
{
    int16_t raw = BQ76920_ReadCurrentRaw();
    // 标准公式：8.44 μV/LSB
    return (float)raw * 8.44f / BQ_SENSE_RESISTOR_mOhm;
}

float BQ76920_ReadCurrent_A(void)
{
    return BQ76920_ReadCurrent_mA() / 1000.0f;
}

/* ====================== NTC 温度读取 ====================== */
float BQ76920_ReadTemperature(void)
{
    uint8_t high = BQ_ReadReg(BQ_REG_TS1_HI);
    uint8_t low  = BQ_ReadReg(BQ_REG_TS1_LO);
    uint16_t ts_raw = ((uint16_t)high << 8) | low;

    // TS1 电压（mV），0.366 mV/LSB 为典型值
    float Vts = ts_raw * 0.366f;

    // 计算 NTC 电阻（分压公式）
    float Rntc = NTC_PULLUP_RES * (Vts / (3300.0f - Vts));

    // β 参数公式
    float ln = logf(Rntc / NTC_R25);
    float tempK = 1.0f / (1.0f / 298.15f + ln / NTC_B_VALUE);

    return tempK - 273.15f;   // 返回 ℃
}
