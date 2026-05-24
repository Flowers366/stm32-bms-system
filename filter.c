#include "filter.h"
#include <stdint.h>

#define N 10

uint16_t MovingAverage_Filter(uint16_t input)
{
    static uint16_t buffer[N] = {0};
    static uint8_t index = 0;
    uint32_t sum = 0;

    buffer[index++] = input;
    if (index >= N) index = 0;

    for (int i = 0; i < N; i++)
        sum += buffer[i];

    return sum / N;
}
