#include "adc_temp.h"
#include "stm32f1xx_hal.h"

extern ADC_HandleTypeDef hadc1;

static uint16_t ADC_Read(uint32_t channel)
{
    ADC_ChannelConfTypeDef sConfig = {0};

    sConfig.Channel = channel;
    sConfig.Rank = ADC_REGULAR_RANK_1;
    sConfig.SamplingTime = ADC_SAMPLETIME_239CYCLES_5;

    HAL_ADC_ConfigChannel(&hadc1, &sConfig);

    HAL_ADC_Start(&hadc1);
    HAL_ADC_PollForConversion(&hadc1, 10);

    return HAL_ADC_GetValue(&hadc1);
}

float Get_Temperature(void)
{
    uint16_t adc = ADC_Read(ADC_CHANNEL_1);

    float voltage = adc * 3.3f / 4096.0f;

    return (voltage - 0.5f) * 100.0f;
}
