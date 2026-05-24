#include "soc_algorithm.h"

#define SOC_MAX                  100.0f
#define SOC_MIN                  0.0f
#define DEFAULT_CE               0.995f     // 平均库仑效率
#define REST_CURRENT_TH          0.05f      // 静置电流阈值 (A)
#define FUSION_FACTOR            0.1f       // OCV校正平滑因子 (可调 0.05~0.3)

// 典型NMC锂电池 OCV-SOC 表 (电压从低到高，SOC 0~100%)
// 适用于3.0~4.2V单体，25°C，实际项目建议替换为自家电池实测表
static const float ocv_soc_table[][2] = {
    {3.00f,  0.0f},   {3.20f,  5.0f},  {3.40f, 10.0f},
    {3.55f, 20.0f},  {3.65f, 30.0f},  {3.75f, 40.0f},
    {3.82f, 50.0f},  {3.88f, 60.0f},  {3.94f, 70.0f},
    {4.00f, 80.0f},  {4.06f, 90.0f},  {4.10f, 95.0f},
    {4.15f, 98.0f},  {4.18f, 99.0f},  {4.20f,100.0f}
};

#define OCV_TABLE_SIZE  (sizeof(ocv_soc_table) / sizeof(ocv_soc_table[0]))

// 线性插值查表：电压 → SOC (%)
static float get_soc_from_ocv(float voltage)
{
    if (voltage <= ocv_soc_table[0][0])  return SOC_MIN;
    if (voltage >= ocv_soc_table[OCV_TABLE_SIZE-1][0]) return SOC_MAX;

    for (int i = 0; i < OCV_TABLE_SIZE - 1; i++)
    {
        float v1 = ocv_soc_table[i][0];
        float s1 = ocv_soc_table[i][1];
        float v2 = ocv_soc_table[i+1][0];
        float s2 = ocv_soc_table[i+1][1];

        if (voltage >= v1 && voltage <= v2)
        {
            return s1 + (s2 - s1) * (voltage - v1) / (v2 - v1);
        }
    }
    return 50.0f; // 异常情况
}

static float clamp(float val, float minv, float maxv)
{
    if (val < minv) return minv;
    if (val > maxv) return maxv;
    return val;
}

void SOC_Init(SocEstimator_t *est, float initial_soc, float capacity_ah, uint32_t min_rest_time_ms)
{
    if (est == NULL) return;

    est->capacity_ah = (capacity_ah > 0.001f) ? capacity_ah : 3.7f;
    est->coulomb_efficiency = DEFAULT_CE;
    est->min_rest_time_ms   = min_rest_time_ms;
    est->rest_current_threshold = REST_CURRENT_TH;
    est->fusion_factor      = FUSION_FACTOR;

    SOC_Reset(est, initial_soc);

    est->zero_current_timer = 0;
    est->last_current = 0.0f;
    est->ocv_initialized = 1;
    est->initialized = 1;
}

float SOC_Update(SocEstimator_t *est, float current, float voltage, uint32_t dt_ms)
{
    if (est == NULL || est->initialized == 0) return 50.0f;

    if (dt_ms == 0) return est->soc;

    // 1. 库仑计数更新
    float dt_hours = (float)dt_ms / 3600000.0f;             // ms → hours
    float delta_q = current * dt_hours;                     // Ah
    float delta_soc = (delta_q / est->capacity_ah) * 100.0f * est->coulomb_efficiency;

    // current > 0 放电 → SOC减少；current < 0 充电 → SOC增加
    est->soc -= delta_soc;

    // 2. 静置检测 & OCV校正
    if (est->last_current >= -est->rest_current_threshold &&
        est->last_current <= est->rest_current_threshold)
    {
        est->zero_current_timer += dt_ms;
    }
    else
    {
        est->zero_current_timer = 0;
    }

    if (est->zero_current_timer >= est->min_rest_time_ms)
    {
        // 认为已静置，电压≈OCV
        float ocv_soc = get_soc_from_ocv(voltage);

        // 平滑融合（避免跳变）
        est->soc += (ocv_soc - est->soc) * est->fusion_factor;
    }

    // 3. 限幅
    est->soc = clamp(est->soc, SOC_MIN, SOC_MAX);

    est->last_current = current;
    return est->soc;
}

void SOC_Reset(SocEstimator_t *est, float new_soc)
{
    if (est == NULL) return;
    est->soc = clamp(new_soc, SOC_MIN, SOC_MAX);
    est->zero_current_timer = 0;
    est->initialized = 1;
}

float SOC_Get(const SocEstimator_t *est)
{
    if (est == NULL || est->initialized == 0) return 0.0f;
    return est->soc;
}
