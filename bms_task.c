#include "bms_task.h"
#include "bq76920.h"
#include "can_bus.h"
#include "soc_algorithm.h"
#include "filter.h"
#include <stdio.h>
#include "main.h"           // 为了 HAL_GetTick()

/* ====================== 全局变量 ====================== */
static SocEstimator_t soc_estimator;    // SOC 估算器实例

/* ====================== 初始化函数 ====================== */
void BMS_Task_Init(void)
{
    BQ76920_Init();

    // SOC 估算器初始化
    // 参数说明：
    //   initial_soc       : 初始SOC（可从 EEPROM 或首次 OCV 估算）
    //   capacity_ah       : 实际电池容量（Ah），请根据你的电池修改！
    //   min_rest_time_ms  : 静置判断时间（ms），建议 3~10 分钟
    SOC_Init(&soc_estimator, 50.0f, 2.5f, 300000UL);

    printf("BMS Task Initialized Successfully!\r\n");
    printf("SOC module init, capacity=%.2fAh, initial SOC=%.1f%%\r\n",
           soc_estimator.capacity_ah, SOC_Get(&soc_estimator));
}

/* ====================== 主任务函数 ====================== */
void BMS_Task(void)
{
    uint16_t cell1_mv, cell2_mv, cell3_mv;
    float temp_c;
    float pack_voltage_v;
    float current_a;

    // 计算本次循环时间间隔（ms）
    static uint32_t last_tick = 0;
    uint32_t current_tick = HAL_GetTick();
    uint32_t dt_ms = (last_tick == 0) ? 100 : (current_tick - last_tick);
    last_tick = current_tick;

    // 1. 读取单体电压（mV）
    cell1_mv = BQ76920_ReadCellVoltage(0);
    cell2_mv = BQ76920_ReadCellVoltage(1);
    cell3_mv = BQ76920_ReadCellVoltage(2);

    // 2. 移动平均滤波（假设 MovingAverage_Filter 返回 uint16_t）
    cell1_mv = MovingAverage_Filter(cell1_mv);
    cell2_mv = MovingAverage_Filter(cell2_mv);
    cell3_mv = MovingAverage_Filter(cell3_mv);

    // 3. 计算电池组总电压（V），用于 OCV 校正
    pack_voltage_v = (cell1_mv + cell2_mv + cell3_mv) / 1000.0f;

    // 4. 获取电流（A）—— 直接使用 BQ76920 驱动
    current_a = BQ76920_ReadCurrent_A();

    // 5. 读取温度（℃）—— 使用 BQ76920 温度读取函数（NTC）
    temp_c = BQ76920_ReadTemperature();

    // 6. 更新 SOC（库仑计数 + 静置 OCV 校正）
    SOC_Update(&soc_estimator, current_a, pack_voltage_v, dt_ms);

    // 7. 获取当前 SOC 值
    float current_soc = SOC_Get(&soc_estimator);

    // 8. 通过 CAN 发送数据
    CAN_SendBatteryData(cell1_mv, cell2_mv, cell3_mv,
                        (uint16_t)(temp_c * 10),      // 温度放大10倍发送
                        (uint8_t)current_soc);        // SOC 取整发送

    // 9. 每 1000ms 打印一次状态（调试用）
    static uint32_t print_tick = 0;
    if (current_tick - print_tick >= 1000)
    {
        printf("C1:%4d mV  C2:%4d mV  C3:%4d mV  |  T:%.1f C  I:%.2fA  |  SOC:%.1f%%\r\n",
               cell1_mv, cell2_mv, cell3_mv, temp_c, current_a, current_soc);
        print_tick = current_tick;
    }
}
