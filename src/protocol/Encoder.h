//////////////////////////////////4倍频版本
// #ifndef ENCODER_H
// #define ENCODER_H
// #include <gpiod.h>
// #include <time.h>
// #include <math.h
// #include <atomic>

// #define GPIO_CHIP_PATH "/dev/gpiochip0"
// #define ENCODER_A_PIN  19                  
// #define ENCODER_B_PIN  20                  
// #define ENCODER_RESOLUTION 400             
// #define PULSES_PER_ROTATION (ENCODER_RESOLUTION * 4)  // 4倍频（1600脉冲/转）
// #define DIAMETER_PER_ROTATION 10            // 直径（cm）
// #define FILTER_SAMPLES 4                   // 4级滤波（增强抗干扰）
// #define FILTER_INTERVAL_US 50              // 50us滤波间隔（过滤低速抖动）
// #define MIN_PULSE_INTERVAL_US 200          // 200us最小脉冲间隔（适配中低速）
// #define STOP_DELAY_MS 100                  

// extern std::atomic<long long> net_pulses;
// extern std::atomic<long long> total_pulses_total;
// extern volatile int last_a;
// extern volatile int last_b;        
// extern std::atomic<int> direction;
// extern std::atomic<long long> last_pulse_time;  
// extern struct gpiod_chip *chip;
// extern struct gpiod_line *line_a;
// extern struct gpiod_line *line_b;

// extern std::atomic<int> pulse_divider;
// extern std::atomic<long long> pulse_counter;
// extern std::atomic<long long> last_trigger_pulse;

// static inline long long get_current_time_us() {
//     struct timespec ts;
//     clock_gettime(CLOCK_MONOTONIC, &ts);
//     return ts.tv_sec * 1000000 + ts.tv_nsec / 1000;
// }


// void sigint_handler(int sig);


// int gpio_filtered_read(struct gpiod_line *line);


// int check_quadrature_valid(int curr_a, int curr_b, int last_a, int last_b);


// int gpiod_init();
// void encoder_event_loop();



// void set_pulse_divider(int divider);
// bool should_trigger_sampling();
// long long get_pulse_step();

// #endif // ENCODER_H


///////////////////////////////////单瓶版本
#ifndef ENCODER_H
#define ENCODER_H
#include <gpiod.h>
#include <time.h>
#include <math.h>
#include <atomic>

#define GPIO_CHIP_PATH "/dev/gpiochip0"
#define ENCODER_A_PIN  19                  // 使用A相
#define ENCODER_RESOLUTION 400             // 编码器线数
// 400线编码器每转产生400×2=800个脉冲（上升沿+下降沿）
#define PULSES_PER_ROTATION (ENCODER_RESOLUTION * 2)  // 800脉冲/转
#define DIAMETER_PER_ROTATION 10           // 直径（cm）
#define FILTER_SAMPLES 5                   // 增强滤波（增加到5级）
#define FILTER_INTERVAL_US 50              // 增大滤波间隔
#define MIN_PULSE_INTERVAL_US 200          // 增大最小脉冲间隔
#define STOP_DELAY_MS 100                  

extern std::atomic<long long> net_pulses;
extern std::atomic<long long> total_pulses_total;
extern volatile int last_a;               // 保留A相状态
extern std::atomic<int> direction;        // 方向判断
extern std::atomic<long long> last_pulse_time;  
extern struct gpiod_chip *chip;
extern struct gpiod_line *line_a;         // A相线路

extern std::atomic<int> pulse_divider;
extern std::atomic<long long> pulse_counter;
extern std::atomic<long long> last_trigger_pulse;

static inline long long get_current_time_us() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000000 + ts.tv_nsec / 1000;
}

void sigint_handler(int sig);
int gpio_filtered_read(struct gpiod_line *line);
int gpiod_init();
void encoder_event_loop();

void set_pulse_divider(int divider);
bool should_trigger_sampling();
long long get_pulse_step();

#endif // ENCODER_H
