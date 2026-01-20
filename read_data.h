#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#define MAX_COLUMNS 20
#define MAX_LINE_LENGTH 256
#define MAX_ROWS 100000


typedef struct {
    double** data;      // 数据矩阵
    int rows;           // 行数
    int cols;           // 列数
    char** column_names; // 列名
    int num_columns;    // 实际列数
} DataFrame;

typedef struct {
    double* signal;     // 信号数据
    int length;         // 信号长度
} SignalData;

DataFrame* read_csv_segment(const char* filename, int start_row, int end_row);
void free_dataframe(DataFrame* df);
void print_dataframe_info(DataFrame* df);
void write_csv(const char* filename, double* data, int n);
void medfilt(double* signal, int n, int kernel_size);
double* extract_column_data(DataFrame* df, const char* column_name, int* length);


