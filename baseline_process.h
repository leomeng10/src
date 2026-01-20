#ifndef BASELINE_PROCESS_H
#define BASELINE_PROCESS_H

#include <stdio.h>

typedef struct {
    double current_value;   // 当前基线值
    double alpha;           // 学习率 (0.0 ~ 1.0)，越小变化越慢
    int is_initialized;     // 是否已初始化
} BaselineTracker;

/**
 * 初始化基线追踪器
 * @param tracker 指针
 * @param initial_value 初始值
 * @param alpha 学习率 (建议 0.05)
 */
void init_baseline(BaselineTracker* tracker, double initial_value, double alpha);

/**
 * 更新基线并返回去基线后的净值
 * @param tracker 指针
 * @param raw_val 当前原始采样点
 * @param is_stable 当前信号是否稳定（波动小，且非触摸状态）
 * @return clean_val (raw_val - updated_baseline)
 */
double update_and_get_clean(BaselineTracker* tracker, double raw_val, int is_stable);

/**
 * 仅获取去基线后的值（不更新基线）
 * 用于在触摸发生时保持基线冻结
 */
double get_clean_value(BaselineTracker* tracker, double raw_val);

#endif // BASELINE_PROCESS_H
