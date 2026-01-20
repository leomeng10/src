#include "slide_dir_detect.h"
#include <stdio.h>
#include "touch_detect.h"
double remap_position(double raw_pos) {
    if (raw_pos < 0) return -1.0;
    double percent = (raw_pos - RAW_MIN_POS) / (RAW_MAX_POS - RAW_MIN_POS);
    double mapped_pos = percent * TARGET_MAX_POS;

    if (mapped_pos < 0.0) mapped_pos = 0.0;
    if (mapped_pos > TARGET_MAX_POS) mapped_pos = TARGET_MAX_POS;

    return mapped_pos;
}

//重心计算
double calc_weighted_centroid(double v0, double v1, double v2) {
    if (v0 < 0 || v1<0 || v2<0) return 0;
    
    double w0=v0*v0;
    double w1=v1*v1;
    double w2=v2*v2;
    double total_energy =w0 + w1 + w2;

    // 阈值判断：如果信号太弱，视为无触摸
    if (v0 < TOUCH_THRESHOLD&& v1<TOUCH_THRESHOLD && v2<TOUCH_THRESHOLD) {
        return -1.0; 
    }

    // 重心计算 
    double weighted_sum = (w0 * 2.0) + (w1* 1.0) + (w2 * 0.0);
    double position = weighted_sum / total_energy;

    return position;
}

void apply_common_mode_rejection(double* v0, double* v1, double* v2) {
    double min_val = *v0;
    if (*v1 < min_val) min_val = *v1;
    if (*v2 < min_val) min_val = *v2;

    if (min_val < 0) min_val = 0;
    double remove_val = min_val * 0.9; 

    *v0 -= remove_val;
    *v1 -= remove_val;
    *v2 -= remove_val;
    
    if (*v0 < 0) *v0 = 0;
    if (*v1 < 0) *v1 = 0;
    if (*v2 < 0) *v2 = 0;
}

/**
 * 计算滑动方向
 * @param pos_array: 位置数组
 * @param len: 数组长度
 * @return 方向枚举
 */
Direction get_slide_direction(double* pos_array, int len) {
    if (len < 3) return CLICK;
    int valid_start = 0;
    int valid_end = len - 1;  
    int n = valid_end - valid_start + 1;
    if (n < 3) return CLICK; 
    // 计算斜率
    double sum_x = 0, sum_y = 0, sum_xy = 0, sum_xx = 0; 
    for (int i = 0; i < n; i++) {
        double x = (double)i;
        double y = pos_array[valid_start + i]; 
        sum_x += x;
        sum_y += y;
        sum_xy += (x * y);
        sum_xx += (x * x);
    }

    double slope = (n * sum_xy - sum_x * sum_y) / (n * sum_xx - sum_x * sum_x);   
    // 计算最大位移
    double max_pos=get_window_max(pos_array,0,len);
    double min_pos=get_window_min(pos_array,0,len); 
    double mean_pos=get_window_mean(pos_array,0,len);
    double total_disp = max_pos - min_pos;

    printf("slope:%.4f total_disp:%.3f\n",slope,total_disp);

    double SLOPE_TH = SLIDE_SLOPE_TH;   //斜率绝对值
    double DISP_TH = SLIDE_DISP_TH;    //总位移

    if (fabs(slope) > SLOPE_TH && fabs(total_disp) > DISP_TH) {
        if (slope > 0) return SLIDE_UP;
        else return SLIDE_DOWN;
    } 
    else {
        return CLICK; // 
    }
}


void on_gesture_detected(Direction dir) {
    switch (dir) {
        case SLIDE_UP:
            printf(">>> SLIDE UP \n");
            break;
        case SLIDE_DOWN:
            printf(">>> SLIDE DOWN\n");
            break;
        case CLICK:
            printf(">>> CLICK\n");
            break;
        default:
            printf(">>> Ignored\n");
            break;
    }
}
