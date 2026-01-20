#include "touch_detect.h"
#include <string.h>

double get_window_max(double* data, int start, int len) {
    double max_val = -1e9;
    for (int i = 0; i < len; i++) {
        if (data[start + i] > max_val) max_val = data[start + i];
    }
    return max_val;
}
double get_window_min(double* data, int start, int len) {
    double min_val = 1e9;
    for (int i = 0; i < len; i++) {
        if (data[start + i] < min_val) min_val = data[start + i];
    }
    return min_val;
}
double get_window_mean(double* data, int start, int len) {
    double sum = 0;
    for (int i = 0; i < len; i++) {
        sum += data[start + i];
    }
    return sum / len;
}

TouchResult detect_touch_with_dynamic_baseline(double* raw_data, double* clean_data_out, double* baseline_out, int n, double diff_th, double raw_th) {
    TouchResult result;
    result.event_count = 0;
    int unstable_timer = 0;           // 不稳定状态计数器
    const int FAST_RECOVERY_TICKS = 200;
    int max_events = 100;
    result.events = (TouchEvent*)malloc(max_events * sizeof(TouchEvent));
    memset(result.events, 0, max_events * sizeof(TouchEvent));

    if (n <= 0) return result;

    BaselineTracker baseline_tracker;
    
    double initial_bl = get_window_mean(raw_data, 0, (n > 20) ? 20 : n);
    init_baseline(&baseline_tracker, initial_bl, 0.05);

    int in_touch = 0;
    int start_index = 0;
    int last_end_index = 0;
    int min_duration = 2; 
    int window_size = 5;
    int baseline_window = 20;
    for (int i = 0; i < n; i++) {
        // --- A. 实时基线处理 ---
        int is_stable = 0;
        
        if (!in_touch) {
            int w_start = (i >=baseline_window) ? (i - baseline_window + 1) : 0;
            int w_len = i - w_start + 1;
            
            double win_raw_max = get_window_max(raw_data, w_start, w_len);
            double win_raw_min = get_window_min(raw_data, w_start, w_len);
            double fluctuation = win_raw_max - win_raw_min;

            if (fluctuation < raw_th * 0.2) {
                is_stable = 1;
            }
        }

        if (!in_touch && !is_stable) {

            unstable_timer++;
            
            if (unstable_timer > FAST_RECOVERY_TICKS) {
                // 触发快速恢复：强制将基线重置为当前窗口均值
                init_baseline(&baseline_tracker, raw_data[i], 0.05); 
                
                // 重置计时器
                unstable_timer = 0;
                printf("Warning: Fast Recovery Triggered at index %d\n", i);
            }
        } else {
            // 一旦进入触摸状态，或信号变稳定，计数器归零
            unstable_timer = 0;
        }

        double current_clean = update_and_get_clean(&baseline_tracker, raw_data[i], is_stable);
        
        if (clean_data_out) {
            clean_data_out[i] = current_clean;
        }


        if (baseline_out) {
            baseline_out[i] = baseline_tracker.current_value;
        }

        // --- B. 触摸检测逻辑 ---
        if (i < window_size) continue;

        int w_start = i - window_size + 1;
        int w_len = window_size;

        double win_diff_max = -1e9;
        double win_diff_min = 1e9;
        
        for(int k = w_start + 1; k < w_start + w_len; k++) {
            double diff = clean_data_out[k] - clean_data_out[k-1];
            if(diff > win_diff_max) win_diff_max = diff;
            if(diff < win_diff_min) win_diff_min = diff;
        }

        double win_clean_max = get_window_max(clean_data_out, w_start, w_len);
        
        int has_press_edge = (win_diff_max > diff_th);
        int is_level_high = (win_clean_max > raw_th * 0.8);
        int is_level_low = (win_clean_max < raw_th * 0.5);

        if (!in_touch) {
            if (has_press_edge && is_level_high && i > (last_end_index + 10)) {
                in_touch = 1;
                start_index = i; 
            }
        } else {
            int is_release_edge = (win_diff_min < (-diff_th * 0.7));
            
            if (is_level_low || is_release_edge) {
                int end_index = i;
                int duration = end_index - start_index;

                if (duration >= min_duration) {
                    if (result.event_count < max_events) {
                        result.events[result.event_count].start_index = start_index;
                        result.events[result.event_count].end_index = end_index;
                        result.events[result.event_count].duration = duration;
                        result.events[result.event_count].max_diff = get_window_max(clean_data_out, start_index, duration); 
                        result.event_count++;
                    }
                    in_touch = 0;
                    last_end_index = end_index;
                } else {
                    in_touch = 0; 
                }
            }
        }
    }

    return result;
}