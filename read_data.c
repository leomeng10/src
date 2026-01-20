#include "read_data.h"


DataFrame* read_csv_segment(const char* filename, int start_row, int end_row) {
    FILE* file = fopen(filename, "r");
    if (!file) {
        printf("Error: File %s not found.\n", filename);
        return NULL;
    }
    
    DataFrame* df = (DataFrame*)malloc(sizeof(DataFrame));
    df->rows = 0;
    df->cols = 0;
    df->num_columns = 0;
    df->column_names = NULL;
    
    // 读取第一行获取列名
    char line[MAX_LINE_LENGTH];
    if (fgets(line, MAX_LINE_LENGTH, file)) {
        // 去除换行符
        line[strcspn(line, "\n")] = 0;
        line[strcspn(line, "\r")] = 0;
        
        // 解析列名
        df->column_names = (char**)malloc(MAX_COLUMNS * sizeof(char*));
        char* token = strtok(line, ",");
        while (token && df->num_columns < MAX_COLUMNS) {
            
            while (*token == ' ') token++;
            char* end = token + strlen(token) - 1;
            while (end > token && *end == ' ') end--;
            *(end + 1) = '\0';
            
            df->column_names[df->num_columns] = strdup(token);
            df->num_columns++;
            token = strtok(NULL, ",");
        }
        df->cols = df->num_columns;
    }
    
    // 跳过前面的行
    int current_row = 0;
    while (current_row < start_row && fgets(line, MAX_LINE_LENGTH, file)) {
        current_row++;
    }
    
    // 计算需要读取的行数
    int rows_to_read = (end_row == -1) ? MAX_ROWS : (end_row - start_row);
    if (rows_to_read <= 0) {
        printf("Error: Invalid row range.\n");
        fclose(file);
        free_dataframe(df);
        return NULL;
    }
    
    // 分配内存
    df->data = (double**)malloc(rows_to_read * sizeof(double*));
    
    for (int i = 0; i < rows_to_read; i++) {
        df->data[i] = (double*)calloc(df->cols, sizeof(double));
    }
    
    // 读取数据
    int row_count = 0;
    while (row_count < rows_to_read && fgets(line, MAX_LINE_LENGTH, file)) {
        // 跳过注释行
        if (line[0] == '#' || line[0] == '\n') continue;
        
        char* token = strtok(line, ",");
        int col_count = 0;
        
        while (token && col_count < df->cols) {
            
            while (*token == ' ') token++;
            char* end = token + strlen(token) - 1;
            while (end > token && isspace(*end)) end--;
            *(end + 1) = '\0';
            
            df->data[row_count][col_count] = atof(token);
            col_count++;
            token = strtok(NULL, ",");
        }
        row_count++;
    }
    
    df->rows = row_count;
    fclose(file);
    
    printf("Successfully loaded %d rows with %d columns\n", df->rows, df->cols);
    return df;
}

void free_dataframe(DataFrame* df) {
    if (!df) return;
    
    if (df->column_names) {
        for (int i = 0; i < df->num_columns; i++) {
            free(df->column_names[i]);
        }
        free(df->column_names);
    }
    
    if (df->data) {
        for (int i = 0; i < df->rows; i++) {
            free(df->data[i]);
        }
        free(df->data);
    }
    
    free(df);
}

void print_dataframe_info(DataFrame* df) {
    printf("DataFrame Info:\n");
    printf("  Rows: %d\n", df->rows);
    printf("  Columns: %d\n", df->cols);
    printf("  Column names: ");
    for (int i = 0; i < df->num_columns; i++) {
        printf("%s ", df->column_names[i]);
    }
    printf("\n");
    // 打印前5行数据
    printf("First 5 rows:\n");
    for (int i = 0; i < 5 && i < df->rows; i++) {
        printf("Row %d: ", i);
        for (int j = 0; j < df->cols; j++) {
            printf("%.2f ", df->data[i][j]);
        }
        printf("\n");
    }
}

void medfilt(double* signal, int n, int kernel_size) {
    if (kernel_size < 3 || kernel_size % 2 == 0) {
        printf("Error: Kernel size must be odd and >= 3\n");
        return;
    }
    
    double* temp = (double*)malloc(n * sizeof(double));
    memcpy(temp, signal, n * sizeof(double));
    
    int half = kernel_size / 2;
    
    for (int i = half; i < n - half; i++) {
        double* window = (double*)malloc(kernel_size * sizeof(double));
        for (int j = 0; j < kernel_size; j++) {
            window[j] = temp[i - half + j];
        }
        
        for (int j = 0; j < kernel_size - 1; j++) {
            for (int k = 0; k < kernel_size - j - 1; k++) {
                if (window[k] > window[k + 1]) {
                    double tmp = window[k];
                    window[k] = window[k + 1];
                    window[k + 1] = tmp;
                }
            }
        }
        

        signal[i] = window[half];
        free(window);
    }
    
    free(temp);
}

int find_column_index(DataFrame* df, const char* column_name) {
    for (int i = 0; i < df->num_columns; i++) {
        if (strcmp(df->column_names[i], column_name) == 0) {
            return i;
        }
    }
    return -1;
}

double* extract_column_data(DataFrame* df, const char* column_name, int* length) {
    int col_idx = find_column_index(df, column_name);
    if (col_idx == -1) {
        printf("Error: Column %s not found\n", column_name);
        *length = 0;
        return NULL;
    }
    
    double* data = (double*)malloc(df->rows * sizeof(double));
    for (int i = 0; i < df->rows; i++) {
        data[i] = df->data[i][col_idx];
    }
    
    *length = df->rows;
    return data;
}

void write_csv(const char* filename, double* data, int n) {
    FILE* file = fopen(filename, "w");
    if (!file) {
        printf("Error creating file %s\n", filename);
        return;
    }
    
    for (int i = 0; i < n; i++) {
        fprintf(file, "%.6f\n", data[i]);
    }
    
    fclose(file);
    printf("Data written to %s\n", filename);
}
