#include "baseline_process.h"

void init_baseline(BaselineTracker* tracker, double initial_value, double alpha) {
    tracker->current_value = initial_value;
    tracker->alpha = alpha;
    tracker->is_initialized = 1;
}

double update_and_get_clean(BaselineTracker* tracker, double raw_val, int is_stable) {
    if (!tracker->is_initialized) {
        init_baseline(tracker, raw_val, 0.05);
    }

    // 只有在信号稳定（未触摸且噪声低）时才更新基线
    if (is_stable) {
        tracker->current_value = (1.0 - tracker->alpha) * tracker->current_value + 
                                 (tracker->alpha * raw_val);
    }

    double clean_val = raw_val - tracker->current_value;
    if (clean_val < 0) clean_val = 0; // 钳位到0，避免负值干扰
    return clean_val;
}

double get_clean_value(BaselineTracker* tracker, double raw_val) {
    if (!tracker->is_initialized) return 0;
    
    double clean_val = raw_val - tracker->current_value;
    if (clean_val < 0) clean_val = 0;
    
    return clean_val;
}