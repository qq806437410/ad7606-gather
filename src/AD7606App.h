#ifndef ADC_7606_H
#define ADC_7606_H

#include "simple_thread.h"

#include <linux/module.h>
#include <linux/spi/spi.h>
//#include <linux/iio/iio.h>
#include <vector>
#include <mutex>
#include <fstream>
class AD7606App: public SimpleThread
{
private:
    /* data */
public:
    AD7606App(/* args */);
    ~AD7606App();

public:
    float get_adc_scale(int c);
    int get_adc_value(int c);

    bool collect8Channels();
    std::vector<int> getRawValues() const { return raw_values; }

public:
    virtual void do_run();
    virtual void stop();
    bool run_status;
    // void setSamplingIntervalUs(uint32_t interval) {// 采样间隔接口
    //     std::lock_guard<std::mutex> lock(mtx);
    //     sampling_interval_us = interval;
    // }
    void setSamplingIntervalUs(uint32_t interval) {
    std::lock_guard<std::mutex> lock(mtx);
    // 限制最小采样间隔为1000us（1ms），避免线程过度频繁运行
    if (interval < 1000) interval = 1000;
    sampling_interval_us = interval;
}

private:
    std::mutex mtx;
    std::vector<int> raw_values;
    std::vector<std::string> output_cache;
    uint32_t sampling_interval_us;//采样间隔
    std::array<std::ifstream, 8> ad_files;
};

#endif