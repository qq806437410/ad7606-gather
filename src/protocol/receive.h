// receive.h
#ifndef RECEIVE_H
#define RECEIVE_H

#include <vector>

// 标定状态声明
extern bool air_calibration_valid;
extern bool wire_calibration_valid;
extern std::vector<int> air_calibration_values;
extern std::vector<int> wire_calibration_values;
extern int air_sum;
extern int wire_sum;

// 检查函数
bool checkAirCalibration();
bool checkWireCalibration();

// 数据函数
bool generateAirCalibration();
bool generateWireCalibration();

void receive_data(char command);

#endif