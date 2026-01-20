#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h> 
#include "read_data.h"
#include "touch_detect.h"
#include "slide_dir_detect.h"
#include <time.h>

int main(int argc, char* argv[]) {
    clock_t t0 = clock(); 
    printf("=== Slide Detect (Independent Baseline Tracking) ===\n");
    
    char* filename = "E:\\Proj_files\\test_data\\202601073\\slide_data\\slide_h1.csv";
    if (argc > 1) filename = argv[1];

    DataFrame* df = read_csv_segment(filename, 0, -1);
    if (!df) {
        printf("Failed to read data\n");
        return 0;
    }
    
    const char* col_names[] = {"CN0", "CN3", "CN7"};
    int num_channels = 3;
    
    // 分配内存
    double* raw_channels_data[3] = {NULL};
    double* clean_channels_data[3] = {NULL};
    double* baseline_data[3] = {NULL}; // 用于存储基线历史
    
    int data_length = 0;

    // --- 数据加载 ---
    for (int i = 0; i < num_channels; i++) {
        int len = 0;
        double* signal = extract_column_data(df, col_names[i], &len);
        if (!signal) return 1;
        if (data_length == 0) data_length = len;
        
        medfilt(signal, len, 3);
        
        raw_channels_data[i] = signal;
        clean_channels_data[i] = (double*)malloc(len * sizeof(double));
        baseline_data[i] = (double*)malloc(len * sizeof(double)); 
    }

    // --- 3通道独立检测 ---
    TouchResult results[3];
    printf("Processing channels separately ...\n");
    
    for (int i = 0; i < num_channels; i++) {
        results[i] = detect_touch_with_dynamic_baseline(
            raw_channels_data[i], 
            clean_channels_data[i], 
            baseline_data[i], 
            data_length, 
            5000,   
            20000.0 
        );
        printf("  Channel %s: %d events found. Final Baseline: %.2f\n", 
               col_names[i], results[i].event_count, baseline_data[i][data_length-1]);
    }
    
    // --- 融合掩码 ---
    char* touch_mask = (char*)calloc(data_length, sizeof(char));
    for (int i = 0; i < num_channels; i++) {
        for (int k = 0; k < results[i].event_count; k++) {
            TouchEvent evt = results[i].events[k];
            for (int t = evt.start_index; t <= evt.end_index; t++) {
                if (t < data_length) touch_mask[t] = 1;
            }
        }
    }

    // --- 1. 全量日志文件 (包含完整数据) ---
    const char* out_csv_name = "slide_result_log.csv";
    FILE* fp_csv = fopen(out_csv_name, "w");
    if (fp_csv == NULL) return 1;
    fprintf(fp_csv, "Index,CN0_Clean,CN0_Base,CN3_Clean,CN3_Base,CN7_Clean,CN7_Base,Position,Event_ID\n");

    // --- 2. 仅包含事件的纯净文件 ---
    const char* out_events_name = "events_only_data.csv";
    FILE* fp_events = fopen(out_events_name, "w");
    if (fp_events == NULL) {
        printf("Error creating event file.\n");
        return 1;
    }

    fprintf(fp_events, "Index,CN0_Clean,CN0_Base,CN3_Clean,CN3_Base,CN7_Clean,CN7_Base,Position,Event_ID\n");
    printf("Output created: %s (Full Log) and %s (Events Only)\n", out_csv_name, out_events_name);


    printf("\n=== Calculating Centroids & Direction ===\n");
    
    int t = 0;
    int merged_event_id = 1;
    int slide_detect_num = 0;
    double slide_buf[100];
    
    while (t < data_length) {
        double pos_output = 0;
        int current_event_id = 0;

        if (touch_mask[t] == 1) {
            // 事件开始
            int start = t;
            while (t < data_length && touch_mask[t] == 1) t++;
            int end = t - 1;
            int duration = end - start + 1;
            
            printf("\nEvent %d [Time: %d - %d, Dur: %d]\n", merged_event_id, start, end, duration);
            printf("\n--- Detected Event %d [Time: %d - %d, Dur: %d] ---\n", 
                   merged_event_id, start, end, duration);
            printf("Index\tCN0\tCN3\tCN7\tPosition\n");
            int buf_idx = 0;
            double filter_buf[3] = {0}; 
            int filter_cnt = 0;   
            current_event_id = merged_event_id;

            // 回溯处理这一段事件的数据
            for (int k = start; k <= end; k++) {
                double v0 = clean_channels_data[0][k];
                double v1 = clean_channels_data[1][k];
                double v2 = clean_channels_data[2][k];               
                // 1. 写到 log 文件
                
                

                //apply_common_mode_rejection(&v0, &v1, &v2);
                fprintf(fp_csv, "%d,%.0f,%.2f,%.0f,%.2f,%.0f,%.2f,", 
                        k, v0, baseline_data[0][k], v1, baseline_data[1][k], v2, baseline_data[2][k]);
                
                // 2.写到 event only 文件
                fprintf(fp_events, "%d,%.0f,%.2f,%.0f,%.2f,%.0f,%.2f,", 
                        k, v0, baseline_data[0][k], v1, baseline_data[1][k], v2, baseline_data[2][k]);
                double raw_pos = calc_weighted_centroid(v0, v1, v2);

                double final_pos_output = 0.0;

                if (raw_pos > 0) {
                    double final_pos = remap_position(raw_pos);
                    
                    filter_buf[0] = filter_buf[1]; filter_buf[1] = filter_buf[2]; filter_buf[2] = final_pos;
                    if (filter_cnt < 2) {
                        filter_cnt++;
                        if(filter_cnt==1) filter_buf[0]=filter_buf[1]=final_pos;
                    } else {
                        double a=filter_buf[0], b=filter_buf[1], c=filter_buf[2];
                        double tmp;
                        if(a>b){tmp=a;a=b;b=tmp;} 
                        if(b>c){tmp=b;b=c;c=tmp;} 
                        if(a>b){tmp=a;a=b;b=tmp;}
                        final_pos = b;
                    }
                    final_pos_output = final_pos;
                    if(buf_idx < 100) slide_buf[buf_idx++] = final_pos;
                } 
                fprintf(fp_csv, "%.4f,%d\n", final_pos_output, current_event_id);
                fprintf(fp_events, "%.4f,%d\n", final_pos_output, current_event_id);
                printf("%d\t%.0f\t%.0f\t%.0f\t%.4f\n", k, v0, v1, v2, final_pos_output);
            }
            
            // 方向判定
            if (buf_idx > 3) {
                medfilt(slide_buf, buf_idx, 3);
                Direction dir = get_slide_direction(slide_buf, buf_idx);
                if ((SLIDE_MODE == 0 && dir == SLIDE_UP) || 
                    (SLIDE_MODE == 1 && dir == SLIDE_DOWN) ||
                    (SLIDE_MODE == 2 && dir == CLICK)) {
                    slide_detect_num++;
                }
                on_gesture_detected(dir);
            }
            merged_event_id++;
        } else {
             fprintf(fp_csv, "%d,%.0f,%.2f,%.0f,%.2f,%.0f,%.2f,0.0000,0\n", 
                        t, 
                        clean_channels_data[0][t], baseline_data[0][t],
                        clean_channels_data[1][t], baseline_data[1][t],
                        clean_channels_data[2][t], baseline_data[2][t]);
             t++;
        }
    }

    float acc_rate = (merged_event_id > 1) ? (float)slide_detect_num/(merged_event_id-1) : 0;
    printf("Total Events: %d, Detected Correctly: %d, Acc Rate: %.2f%%\n", 
            merged_event_id-1, slide_detect_num, acc_rate*100);
    
    fclose(fp_csv);
    fclose(fp_events); 
    free(touch_mask);
    
    for (int i = 0; i < num_channels; i++) {
        if (results[i].events) free(results[i].events);
        free(raw_channels_data[i]);
        free(clean_channels_data[i]);
        free(baseline_data[i]);
    }
    free_dataframe(df); 
    
    return 0;
}