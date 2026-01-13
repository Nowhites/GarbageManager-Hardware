#ifndef PIN_CONFIG_H
#define PIN_CONFIG_H

#include <cstdint>

// 超声波传感器引脚
constexpr int TRIG_PIN = 6; // 触发引脚
constexpr int ECHO_PIN = 5; // 回波引脚


// RGB LED引脚
constexpr int RGB_PIN = 48;            // RGB引脚
constexpr int RGB_COUNT = 1;           // RGB灯数量
constexpr int DEFAULT_BRIGHTNESS = 50; // 默认亮度(0-255)


// 超声波传感器配置
constexpr float MAX_DISTANCE = 150.0;  // 最大测量距离（厘米）

#endif