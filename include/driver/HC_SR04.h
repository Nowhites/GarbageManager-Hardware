#ifndef HC_SR04_H
#define HC_SR04_H

#include <Arduino.h>
#include "manager/ConfigManager.h"

// 定义类型别名，便于使用垃圾桶状态枚举
typedef BinConfig::Status BinStatus;

/**
 * @brief HC-SR04超声波传感器驱动类
 *
 * 用于测量距离并计算垃圾桶容量百分比，支持：
 * 1. 多次测量取平均值提高精度
 * 2. 距离到容量的转换
 * 3. 根据容量判断垃圾桶状态（正常、溢出、离线）
 */
class HC_SR04 {
private:
    int trigPin; // 触发引脚（Trig）
    int echoPin; // 回波引脚（Echo）
    const float soundSpeed = 0.034; // 声速常量（厘米/微秒），20°C空气中的声速
    float minDistance; // 最小有效测量距离（厘米）- 对应100%容量
    float maxDistance; // 最大有效测量距离（厘米）- 对应0%容量
    int overflowThreshold; // 溢出阈值百分比（容量≥此值时视为溢出）

public:
    // ========== 构造函数 ==========

    /**
     * @brief 默认构造函数
     * 使用PinConfig.h中定义的默认引脚
     */
    HC_SR04();

    /**
     * @brief 带引脚参数的构造函数
     * @param trig 触发引脚编号
     * @param echo 回波引脚编号
     */
    HC_SR04(int trig, int echo);

    /**
     * @brief 完整参数构造函数
     * @param trig 触发引脚编号
     * @param echo 回波引脚编号
     * @param minDist 最小有效距离（厘米）
     * @param maxDist 最大有效距离（厘米）
     * @param overflowThreshold 溢出阈值百分比（默认90%）
     */
    HC_SR04(int trig, int echo, float minDist, float maxDist, int overflowThreshold = 90);

    // ========== 初始化函数 ==========

    /**
     * @brief 初始化传感器引脚
     * 设置Trig为输出模式，Echo为输入模式
     */
    void setup() const;

    // ========== 测量功能 ==========

    /**
     * @brief 测量距离
     * @return float 测量距离（厘米），测量失败返回0.0
     *
     * 进行3次测量，去除异常值后取平均值
     * 有效范围：0-150厘米
     */
    float measureDistance() const;

    /**
     * @brief 根据距离计算容量百分比
     * @param distance 测量距离（厘米）
     * @return int 容量百分比（0-100）
     *
     * 计算公式：容量% = (1 - (distance-min)/(max-min)) * 100
     * 距离越近，容量百分比越高
     */
    int calculateCapacity(float distance) const;

    /**
     * @brief 根据容量判断垃圾桶状态
     * @param capacity 容量百分比（0-100）
     * @param wifiConnected WiFi连接状态
     * @return BinStatus 垃圾桶状态（正常、溢出、离线）
     *
     * 判断逻辑：
     * 1. 容量≥溢出阈值 → 溢出状态
     * 2. WiFi未连接 → 离线状态
     * 3. 其他情况 → 正常状态
     */
    BinStatus determineStatus(int capacity, bool wifiConnected) const;

    // ========== 配置函数 ==========

    /**
     * @brief 设置距离范围
     * @param minDist 最小有效距离（厘米）
     * @param maxDist 最大有效距离（厘米）
     */
    void setDistanceRange(float minDist, float maxDist);

    /**
     * @brief 设置溢出阈值
     * @param threshold 溢出阈值百分比（0-100）
     */
    void setOverflowThreshold(int threshold);
};

#endif // HC_SR04_H
