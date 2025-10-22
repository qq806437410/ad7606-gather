//////////////////////////////////4倍频版本
// #include "Encoder.h"
// #include <stdio.h>
// #include <stdlib.h>
// #include <unistd.h>
// #include <signal.h>

// // -------------------------- 全局状态定义 --------------------------
// std::atomic<long long> net_pulses(0);
// std::atomic<long long> total_pulses_total(0);  
// volatile int last_a = 0, last_b = 0;        
// std::atomic<int> direction(0);
// std::atomic<long long> last_pulse_time(0);
// struct gpiod_chip *chip = NULL;
// struct gpiod_line *line_a = NULL;
// struct gpiod_line *line_b = NULL;

// // 新增：分频相关全局变量
// std::atomic<int> pulse_divider(1);           // 分频系数，默认为1
// std::atomic<long long> pulse_counter(0);     // 脉冲计数器
// std::atomic<long long> last_trigger_pulse(0); // 上次触发采样的脉冲数

// // -------------------------- 信号处理 --------------------------
// void sigint_handler(int sig) {
//     if (line_a) gpiod_line_release(line_a);
//     if (line_b) gpiod_line_release(line_b);
//     if (chip)   gpiod_chip_close(chip);
    
//     // 关键修改：使用 load() 方法获取原子变量的值
//     long long net_pulses_val = net_pulses.load();
//     long long total_pulses_val = total_pulses_total.load();
    
//     float net_rotation = (float)net_pulses_val / PULSES_PER_ROTATION;
//     float total_rotation = (float)total_pulses_val / PULSES_PER_ROTATION;
//     float circumference = DIAMETER_PER_ROTATION * M_PI;  
//     float net_length = fabs(net_rotation) * circumference;
//     float total_length = total_rotation * circumference;
    
//     printf("\n\n==================== 程序退出 ====================\n");
//     // 输出时使用获取到的普通变量值
//     printf("  总累计脉冲数：%lld | 净脉冲数：%lld\n", total_pulses_val, net_pulses_val);
//     printf("  总旋转圈数：%.3f | 净旋转圈数：%.3f\n", total_rotation, net_rotation);
//     printf("  总检测长度：%.2f cm | 净检测长度：%.2f cm\n", total_length, net_length);
//     printf("  当前分频系数：%d\n", pulse_divider.load());
//     printf("==================================================\n");
//     exit(0);
// }

// // -------------------------- 多级滤波函数 --------------------------
// int gpio_filtered_read(struct gpiod_line *line) {
//     int val = -1, prev_val = -1, count = 0;
//     while (count < FILTER_SAMPLES) {
//         val = gpiod_line_get_value(line);
//         if (val < 0) {
//             perror("GPIO读取失败（滤波中）");
//             usleep(FILTER_INTERVAL_US);
//             continue;
//         }
//         if (prev_val == -1 || val == prev_val) {
//             prev_val = val;
//             count++;
//         } else {
//             count = 0;
//             prev_val = -1;
//         }
//         usleep(FILTER_INTERVAL_US);
//     }
//     return prev_val;
// }

// // -------------------------- 严格正交时序校验 --------------------------
// int check_quadrature_valid(int curr_a, int curr_b, int last_a, int last_b) {
//     if (last_a != curr_a) {  // A相边沿变化
//         if ((last_a == 0 && curr_a == 1) && (curr_b == 0)) return 1;   // A升→B=0：正转
//         if ((last_a == 1 && curr_a == 0) && (curr_b == 1)) return 1;   // A降→B=1：正转
//         if ((last_a == 0 && curr_a == 1) && (curr_b == 1)) return -1;  // A升→B=1：反转
//         if ((last_a == 1 && curr_a == 0) && (curr_b == 0)) return -1;  // A降→B=0：反转
//     }
//     if (last_b != curr_b) {  // B相边沿变化
//         if ((last_b == 0 && curr_b == 1) && (curr_a == 1)) return 1;   // B升→A=1：正转
//         if ((last_b == 1 && curr_b == 0) && (curr_a == 0)) return 1;   // B降→A=0：正转
//         if ((last_b == 0 && curr_b == 1) && (curr_a == 0)) return -1;  // B升→A=0：反转
//         if ((last_b == 1 && curr_b == 0) && (curr_a == 1)) return -1;  // B降→A=1：反转
//     }
//     return 0;  // 无效脉冲
// }

// // -------------------------- 分频相关函数 --------------------------
// void set_pulse_divider(int divider) {
//     if (divider >= 1) {
//         pulse_divider = divider;
//         pulse_counter = 0;  // 重置脉冲计数器
//         printf("分频系数已设置为: %d\n", divider);
//     }
// }

// bool should_trigger_sampling() {
//     int divider = pulse_divider.load();
//     if (divider == 1) {
//         // 分频系数为1时，每个脉冲都触发
//         return true;
//     } else {
//         // 分频系数大于1时，每隔divider-1个脉冲触发一次
//         pulse_counter++;
//         if (pulse_counter >= divider) {
//             pulse_counter = 0;
//             return true;
//         }
//         return false;
//     }
// }

// long long get_pulse_step() {
//     return pulse_divider.load();  // 采样步长等于分频系数
// }

// // -------------------------- GPIO初始化（增加稳定延迟）--------------------------
// int gpiod_init() {
//     chip = gpiod_chip_open(GPIO_CHIP_PATH);
//     if (!chip) { perror("打开GPIO芯片失败"); return -1; }
//     line_a = gpiod_chip_get_line(chip, ENCODER_A_PIN);
//     line_b = gpiod_chip_get_line(chip, ENCODER_B_PIN);
//     if (!line_a || !line_b) { perror("获取A/B相引脚失败"); return -1; }
    
//     // 配置A/B相：双边沿+内部上拉（需外接外部上拉）
//     int ret = gpiod_line_request_both_edges_events_flags(
//         line_a, "AB_Encoder_A", GPIOD_LINE_REQUEST_FLAG_BIAS_PULL_UP
//     );
//     if (ret < 0) { perror("A相配置失败"); return -1; }
//     ret = gpiod_line_request_both_edges_events_flags(
//         line_b, "AB_Encoder_B", GPIOD_LINE_REQUEST_FLAG_BIAS_PULL_UP
//     );
//     if (ret < 0) { perror("B相配置失败"); return -1; }
    
//     // 初始电平校准+100ms稳定延迟
//     last_a = gpio_filtered_read(line_a);
//     last_b = gpio_filtered_read(line_b);
//     usleep(100000);  // 100ms延迟，等待信号稳定
//     last_pulse_time = get_current_time_us();
    
//     float circumference = DIAMETER_PER_ROTATION * M_PI;
//     printf(" 初始化完成：\n");
//     printf("  - A相初始电平：%d | B相初始电平：%d\n", last_a, last_b);
//     printf("  - 编码器参数：%d线，4倍频（每转%d脉冲），周长%.2f cm\n", 
//            ENCODER_RESOLUTION, PULSES_PER_ROTATION, circumference);
//     printf("  - 抗干扰配置：%d级滤波，最小脉冲间隔%d us\n", 
//            FILTER_SAMPLES, MIN_PULSE_INTERVAL_US);
//     printf("  - 当前分频系数：%d\n", pulse_divider.load());
//     return 0;
// }

// void encoder_event_loop() {
//     struct gpiod_line_event event;
//     struct timespec timeout = {0, 100000};  // 100us超时，避免永久阻塞

//     while (1) {
//         // 等待A相或B相事件（带超时，非永久阻塞）
//         int ret_a = gpiod_line_event_wait(line_a, &timeout);
//         int ret_b = gpiod_line_event_wait(line_b, &timeout);

//         if (ret_a > 0 || ret_b > 0) {
//             // 读取事件（优先处理A相，再处理B相）
//             if (ret_a > 0) gpiod_line_event_read(line_a, &event);
//             else gpiod_line_event_read(line_b, &event);

//             // 快速读取当前电平（滤波参数已优化为低延迟）
//             int curr_a = gpio_filtered_read(line_a);
//             int curr_b = gpio_filtered_read(line_b);
//             long long curr_time = get_current_time_us();

//             // 脉冲校验与计数（保持原有逻辑，加锁保护）
//             if (curr_time - last_pulse_time >= MIN_PULSE_INTERVAL_US) {
//                 int dir = check_quadrature_valid(curr_a, curr_b, last_a, last_b);
//                 if (dir != 0) {
//                     direction = dir;
//                     net_pulses += dir;
//                     total_pulses_total += 1;
//                     last_pulse_time = curr_time;
                    
//                     // 分频触发检查
//                     if (should_trigger_sampling()) {
//                         last_trigger_pulse = total_pulses_total.load();
//                     }
//                 }
//             }
//             last_a = curr_a;
//             last_b = curr_b;
//         }
//     }
// }



///////////////////////////////////单瓶版本
#include "Encoder.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>

// 全局状态定义
std::atomic<long long> net_pulses(0);
std::atomic<long long> total_pulses_total(0);  
volatile int last_a = 0;                  // A相历史状态
std::atomic<int> direction(0);
std::atomic<long long> last_pulse_time(0);
struct gpiod_chip *chip = NULL;
struct gpiod_line *line_a = NULL;         // A相线路

// 分频相关全局变量
std::atomic<int> pulse_divider(1);
std::atomic<long long> pulse_counter(0);
std::atomic<long long> last_trigger_pulse(0);

// 信号处理
void sigint_handler(int sig) {
    if (line_a) gpiod_line_release(line_a);
    if (chip)   gpiod_chip_close(chip);
    
    long long net_pulses_val = net_pulses.load();
    long long total_pulses_val = total_pulses_total.load();
    
    float net_rotation = (float)net_pulses_val / PULSES_PER_ROTATION;
    float total_rotation = (float)total_pulses_val / PULSES_PER_ROTATION;
    float circumference = DIAMETER_PER_ROTATION * M_PI;  
    float net_length = fabs(net_rotation) * circumference;
    float total_length = total_rotation * circumference;
    
    printf("\n\n==================== 程序退出 ====================\n");
    printf("  总累计脉冲数：%lld | 净脉冲数：%lld\n", total_pulses_val, net_pulses_val);
    printf("  总旋转圈数：%.3f | 净旋转圈数：%.3f\n", total_rotation, net_rotation);
    printf("  总检测长度：%.2f cm | 净检测长度：%.2f cm\n", total_length, net_length);
    printf("  当前分频系数：%d\n", pulse_divider.load());
    printf("==================================================\n");
    exit(0);
}

// 增强滤波函数
int gpio_filtered_read(struct gpiod_line *line) {
    int val = -1, prev_val = -1, count = 0;
    while (count < FILTER_SAMPLES) {
        val = gpiod_line_get_value(line);
        if (val < 0) {
            perror("GPIO读取失败（滤波中）");
            usleep(FILTER_INTERVAL_US);
            continue;
        }
        if (prev_val == -1 || val == prev_val) {
            prev_val = val;
            count++;
        } else {
            count = 0;
            prev_val = -1;
        }
        usleep(FILTER_INTERVAL_US);
    }
    return prev_val;
}

// 分频相关函数
void set_pulse_divider(int divider) {
    if (divider >= 1) {
        pulse_divider = divider;
        pulse_counter = 0;
        printf("分频系数已设置为: %d\n", divider);
    }
}

bool should_trigger_sampling() {
    int divider = pulse_divider.load();
    if (divider == 1) {
        return true;
    } else {
        pulse_counter++;
        if (pulse_counter >= divider) {
            pulse_counter = 0;
            return true;
        }
        return false;
    }
}

long long get_pulse_step() {
    return pulse_divider.load();
}

// GPIO初始化（检测上升沿和下降沿）
int gpiod_init() {
    chip = gpiod_chip_open(GPIO_CHIP_PATH);
    if (!chip) { perror("打开GPIO芯片失败"); return -1; }
    
    line_a = gpiod_chip_get_line(chip, ENCODER_A_PIN);
    if (!line_a) { perror("获取A相引脚失败"); return -1; }
    
    // 配置为检测上升沿和下降沿事件
    int ret = gpiod_line_request_both_edges_events_flags(
        line_a, "Encoder_A", GPIOD_LINE_REQUEST_FLAG_BIAS_PULL_UP
    );
    if (ret < 0) { perror("A相配置失败"); return -1; }
    
    // 初始电平校准
    last_a = gpio_filtered_read(line_a);
    usleep(100000);  // 100ms稳定延迟
    last_pulse_time = get_current_time_us();
    
    float circumference = DIAMETER_PER_ROTATION * M_PI;
    printf(" 初始化完成：\n");
    printf("  - A相初始电平：%d\n", last_a);
    printf("  - 编码器参数：%d线，每转%d脉冲（上升沿+下降沿），周长%.2f cm\n", 
           ENCODER_RESOLUTION, PULSES_PER_ROTATION, circumference);
    printf("  - 抗干扰配置：%d级滤波，最小脉冲间隔%d us\n", 
           FILTER_SAMPLES, MIN_PULSE_INTERVAL_US);
    printf("  - 当前分频系数：%d\n", pulse_divider.load());
    return 0;
}

// 编码器事件循环（处理A相上升沿和下降沿）
void encoder_event_loop() {
    struct gpiod_line_event event;
    struct timespec timeout = {0, 50000};  // 50us超时

    while (1) {
        // 等待A相任何边沿事件
        int ret_a = gpiod_line_event_wait(line_a, &timeout);

        if (ret_a > 0) {
            // 读取A相事件
            gpiod_line_event_read(line_a, &event);

            // 读取当前A相电平（滤波）
            int curr_a = gpio_filtered_read(line_a);
            long long curr_time = get_current_time_us();

            // 检查脉冲间隔（过滤抖动）
            if (curr_time - last_pulse_time >= MIN_PULSE_INTERVAL_US) {
                // 关键修正：使用event_type成员而非type
                bool is_rising = (event.event_type == GPIOD_LINE_EVENT_RISING_EDGE);
                
                // 改进的方向判断：基于电平变化和时间间隔
                static long long prev_interval = 0;
                long long curr_interval = curr_time - last_pulse_time;
                
                // 首次检测时设置初始方向
                if (prev_interval == 0) {
                    direction = 1;  // 初始方向默认正转
                } else {
                    // 根据间隔变化判断方向
                    direction = (curr_interval < prev_interval * 1.2) ? 1 : -1;
                }
                prev_interval = curr_interval;

                // 更新脉冲计数（每一个边沿都计数）
                net_pulses += direction;
                total_pulses_total += 1;
                last_pulse_time = curr_time;
                
                // 分频触发检查
                if (should_trigger_sampling()) {
                    last_trigger_pulse = total_pulses_total.load();
                }
            }
            last_a = curr_a;
        }
    }
}
