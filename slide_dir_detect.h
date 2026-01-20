// 映射与重心计算参数
#define RAW_MIN_POS 0
#define RAW_MAX_POS 1.8

#define TARGET_MAX_POS 5.0

//#define TOUCH_THRESHOLD 1500
#define TOUCH_THRESHOLD 10000
#define SLIDE_MODE 0        //检测模式  0  SLIDE_UP   1 SLIDE_DOWN  2  CLICK

#define SLIDE_SLOPE_TH 0.06    //斜率绝对值
#define SLIDE_DISP_TH 1.0      //总位移

typedef enum {
    NONE,
    SLIDE_UP,     
    SLIDE_DOWN,   
    CLICK   
} Direction;


double remap_position(double raw_pos);
double calc_weighted_centroid(double v0, double v1, double v2);
void apply_common_mode_rejection(double* v0, double* v1, double* v2);
Direction get_slide_direction(double* pos_array, int len);
void on_gesture_detected(Direction dir);