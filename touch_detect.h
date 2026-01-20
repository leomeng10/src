#ifndef TOUCH_DETECT_H
#define TOUCH_DETECT_H

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "baseline_process.h"

typedef struct {
    int start_index;
    int end_index;
    int duration;
    double max_diff;
} TouchEvent;

typedef struct {
    TouchEvent* events; 
    int event_count;
} TouchResult;

double get_window_max(double* data, int start, int len);
double get_window_mean(double* data, int start, int len) ;
double get_window_min(double* data, int start, int len);

/**
 * 改进后的触摸检测
 * @param raw_data       输入：原始数据
 * @param clean_data_out 输出：去基线后的数据 (需预分配内存)
 * @param baseline_out   输出：记录实时的基线轨迹 (新增参数，需预分配内存，可为NULL)
 * @param n              数据长度
 * @param diff_th        差分阈值
 * @param raw_th         绝对值阈值
 */
TouchResult detect_touch_with_dynamic_baseline(double* raw_data, double* clean_data_out, double* baseline_out, int n, double diff_th, double raw_th);

#endif