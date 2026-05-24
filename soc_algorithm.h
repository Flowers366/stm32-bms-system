#ifndef SOC_ALGORITHM_H
#define SOC_ALGORITHM_H

#include <stdint.h>
#include <stddef.h>
#include <math.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    float soc;                      // 当前SOC (%) [0,100]
    float capacity_ah;              // 标称容量 (Ah)
    float coulomb_efficiency;       // 平均库仑效率 (0.98~0.999，简化用单一值)
    
    // OCV校正相关
    int   ocv_initialized;          // OCV表是否可用
    float last_current;             // 上次电流，用于静置检测
    uint32_t zero_current_timer;    // 电流接近0的累计时间 (ms)
    uint32_t min_rest_time_ms;      // 认为静置的最小时间 (默认建议 300000 ms = 5min)
    float rest_current_threshold;   // 认为“静置”的电流阈值 (A，如 0.05A)
    float fusion_factor;            // OCV校正融合系数 (0.05~0.2，越大校正越激进)
    
    int   initialized;              // 模块是否初始化
} SocEstimator_t;

// 函数声明
void SOC_Init(SocEstimator_t *estimator, float initial_soc, float capacity_ah, uint32_t min_rest_time_ms);
float SOC_Update(SocEstimator_t *estimator, float current, float voltage, uint32_t dt_ms);
void SOC_Reset(SocEstimator_t *estimator, float new_soc);
float SOC_Get(const SocEstimator_t *estimator);

#ifdef __cplusplus
}
#endif

#endif /* SOC_ALGORITHM_H */
