#include "driver/HC_SR04.h"
#include "config/PinConfig.h"

// ========== 构造函数实现 ==========

/**
 * @brief 默认构造函数 - 使用PinConfig.h中的引脚定义
 */
HC_SR04::HC_SR04()
    : trigPin(TRIG_PIN), // 使用PinConfig.h中的TRIG_PIN
      echoPin(ECHO_PIN), // 使用PinConfig.h中的ECHO_PIN
      minDistance(10.0f), // 默认最小距离10cm
      maxDistance(100.0f), // 默认最大距离100cm
      overflowThreshold(90) // 默认溢出阈值90%
{
}

/**
 * @brief 带引脚参数的构造函数
 * @param trig 触发引脚编号
 * @param echo 回波引脚编号
 */
HC_SR04::HC_SR04(const int trig, const int echo)
    : trigPin(trig), // 设置触发引脚
      echoPin(echo), // 设置回波引脚
      minDistance(10.0f), // 使用默认最小距离
      maxDistance(100.0f), // 使用默认最大距离
      overflowThreshold(90) // 使用默认溢出阈值
{
}

/**
 * @brief 完整参数构造函数
 * @param trig 触发引脚编号
 * @param echo 回波引脚编号
 * @param minDist 最小有效距离（厘米）
 * @param maxDist 最大有效距离（厘米）
 * @param overflowThreshold 溢出阈值百分比
 */
HC_SR04::HC_SR04(const int trig, const int echo, const float minDist,
                 const float maxDist, int overflowThreshold)
    : trigPin(trig), // 设置触发引脚
      echoPin(echo), // 设置回波引脚
      minDistance(minDist), // 设置最小距离
      maxDistance(maxDist), // 设置最大距离
      overflowThreshold(overflowThreshold) // 设置溢出阈值
{
}

// ========== 初始化函数实现 ==========

/**
 * @brief 初始化传感器引脚
 *
 * 设置Trig引脚为输出模式，Echo引脚为输入模式
 * 确保Trig引脚初始状态为低电平，防止误触发
 */
void HC_SR04::setup() const {
    pinMode(trigPin, OUTPUT); // 触发引脚设为输出
    pinMode(echoPin, INPUT); // 回波引脚设为输入

    // 确保初始状态为低电平，避免误触发
    digitalWrite(trigPin, LOW);
}

// ========== 测量功能实现 ==========

/**
 * @brief 测量距离
 * @return float 平均距离（厘米），测量失败返回0.0
 *
 * 测量过程：
 * 1. 进行3次测量，每次间隔500微秒
 * 2. 过滤异常值（距离>0且<150cm）
 * 3. 计算有效测量值的平均值
 *
 * HC-SR04工作原理：
 * 1. 给Trig引脚10微秒的高电平脉冲
 * 2. 模块自动发射8个40kHz的超声波脉冲
 * 3. 模块接收回波并在Echo引脚输出高电平脉冲
 * 4. 脉冲宽度与距离成正比
 */
float HC_SR04::measureDistance() const {
    constexpr int NUM_MEASUREMENTS = 3; // 测量次数，多次测量取平均提高精度
    float totalDistance = 0.0; // 总距离累加
    int validCount = 0; // 有效测量次数计数

    for (int i = 0; i < NUM_MEASUREMENTS; i++) {
        // 步骤1：确保触发引脚为低电平（准备阶段）
        digitalWrite(trigPin, LOW);
        delayMicroseconds(2); // 等待2微秒稳定

        // 步骤2：发送10微秒的高电平脉冲到触发引脚
        digitalWrite(trigPin, HIGH);
        delayMicroseconds(10); // HC-SR04要求的触发脉冲宽度
        digitalWrite(trigPin, LOW);

        // 步骤3：读取回波引脚的高电平持续时间（微秒）
        // pulseIn函数会等待引脚变为高电平，然后计时直到变为低电平
        const long duration = pulseIn(echoPin, HIGH);

        // 步骤4：计算距离（厘米）
        // 公式：距离 = (时间 × 声速) ÷ 2
        // 除以2是因为声音走了往返路程
        const float distance = duration * soundSpeed / 2;

        // 步骤5：有效性检测
        // 距离>0且<150cm视为有效测量（HC-SR04最大测量距离约400-500cm）
        // 这里设置150cm是为了过滤明显异常值
        if (distance > 0 && distance < 150.0) {
            totalDistance += distance;
            validCount++;
        }

        // 步骤6：等待一小段时间再进行下一次测量（避免信号干扰）
        // 只有最后一次测量不需要等待
        if (i < NUM_MEASUREMENTS - 1) {
            delayMicroseconds(500); // 500微秒的间隔
        }
    }

    // 如果没有有效测量值，返回0
    if (validCount == 0) {
        return 0.0;
    }

    // 步骤7：计算平均值并返回
    return totalDistance / validCount;
}

/**
 * @brief 根据距离计算容量百分比
 * @param distance 测量距离（厘米）
 * @return int 容量百分比（0-100）
 *
 * 转换公式：
 * 1. distance < minDistance: 返回100%（已经满了）
 * 2. distance > maxDistance: 返回0%（空的）
 * 3. 其他情况：容量% = [1 - (distance-min)/(max-min)] × 100
 */
int HC_SR04::calculateCapacity(const float distance) const {
    // 边界检查：距离小于最小距离，表示垃圾桶已满
    if (distance < minDistance) {
        return 100; // 容量100%
    }

    // 边界检查：距离大于最大距离，表示垃圾桶为空
    if (distance > maxDistance) {
        return 0; // 容量0%
    }

    // 线性转换：距离越近，垃圾越多，容量百分比越高
    // 公式推导：
    // 当distance = minDistance时，capacity = 100%
    // 当distance = maxDistance时，capacity = 0%
    // 中间值线性插值
    const int percent = static_cast<int>(
        (1.0f - (distance - minDistance) / (maxDistance - minDistance)) * 100.0f
    );

    // 确保百分比在0-100范围内（浮点数计算可能产生微小误差）
    return (percent < 0) ? 0 : ((percent > 100) ? 100 : percent);
}

/**
 * @brief 根据容量判断垃圾桶状态
 * @param capacity 容量百分比（0-100）
 * @param wifiConnected WiFi连接状态
 * @return BinStatus 垃圾桶状态
 */
BinStatus HC_SR04::determineStatus(const int capacity, const bool wifiConnected) const {
    // 优先级1：检查是否溢出（容量≥阈值）
    if (capacity >= overflowThreshold) {
        return BinConfig::STATUS_OVERFLOW;
    }

    // 优先级2：检查网络连接状态
    if (!wifiConnected) {
        return BinConfig::STATUS_OFFLINE;
    }

    // 其他情况：正常状态
    return BinConfig::STATUS_NORMAL;
}

// ========== 配置函数实现 ==========

/**
 * @brief 设置距离范围
 * @param minDist 最小有效距离（厘米）
 * @param maxDist 最大有效距离（厘米）
 *
 * 注意：minDist必须小于maxDist
 * 这些值应根据实际垃圾桶尺寸进行校准
 */
void HC_SR04::setDistanceRange(const float minDist, const float maxDist) {
    minDistance = minDist;
    maxDistance = maxDist;
}

/**
 * @brief 设置溢出阈值
 * @param threshold 溢出阈值百分比（0-100）
 *
 * 当垃圾桶容量达到或超过此阈值时，将被判定为溢出状态
 * 通常设置为80-95%，具体取决于垃圾桶类型和使用场景
 */
void HC_SR04::setOverflowThreshold(const int threshold) {
    overflowThreshold = threshold;
}
