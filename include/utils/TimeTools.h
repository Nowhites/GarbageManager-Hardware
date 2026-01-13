#ifndef TIME_TOOLS_H
#define TIME_TOOLS_H

#include <Arduino.h>
#include <WiFi.h>
#include <ctime>

// 前向声明 - 避免循环依赖
class DataManager;

/**
 * @brief 时间工具类
 *
 * 提供时间同步、获取、格式化和管理的功能，支持NTP同步和时区配置
 * 设计为静态类，所有方法和成员都是静态的，无需实例化即可使用
 */
class TimeTools {
public:
    // ========== 配置常量 ==========

    // NTP服务器地址（中国地区可用）
    static constexpr const char *NTP_SERVERS[] = {"cn.pool.ntp.org", "ntp1.aliyun.com", "ntp2.aliyun.com"};

    // 默认时区偏移（GMT+8，北京时间）
    static constexpr long DEFAULT_GMT_OFFSET = 8 * 3600; // 8小时转换为秒

    // 默认夏令时偏移（中国不实行夏令时）
    static constexpr int DEFAULT_DAYLIGHT_OFFSET = 0;

    // ========== 核心公共接口 ==========

    /**
     * @brief 同步网络时间
     * @return true - 同步成功, false - 同步失败
     *
     * 通过NTP服务器同步时间，成功后会更新内部存储的时间
     */
    static bool syncTime();

    /**
     * @brief 获取当前时间戳
     * @return unsigned long - 当前Unix时间戳（秒级）
     *
     * 如果已同步过时间，会计算从上次同步到现在的偏移量
     * 如果未同步，会尝试实时获取系统时间
     */
    static unsigned long getCurrentTime();

    /**
     * @brief 格式化时间戳为字符串
     * @param timestamp 时间戳（秒），为0时使用当前时间
     * @return String - 格式化的时间字符串 (YYYY-MM-DD HH:MM:SS)
     */
    static String formatTime(unsigned long timestamp = 0);

    /**
     * @brief 格式化存储的时间
     * @return String - 存储时间的格式化字符串，如未存储则返回提示
     */
    static String formatStoredTime();

    /**
     * @brief 设置时区
     * @param gmtOffset 时区偏移（秒），如GMT+8为8*3600
     */
    static void setTimeZone(long gmtOffset);

    /**
     * @brief 使用启动时间戳同步时间（带DataManager集成）
     * @param startupTimestamp 项目启动时的基准时间戳
     * @return true - NTP同步成功, false - NTP同步失败（使用启动时间）
     */
    static bool syncTimeWithDataManager(unsigned long startupTimestamp);

    /**
     * @brief 手动设置当前时间
     * @param timestamp 要设置的时间戳
     */
    static void setCurrentTime(unsigned long timestamp);

    /**
     * @brief 获取基于启动时间的时间戳
     * @param baseTimestamp 项目启动时的基准时间戳
     * @return unsigned long - 基于启动时间计算出的当前时间戳
     */
    static unsigned long getStartupTimestamp(unsigned long baseTimestamp);

    // ========== 状态查询接口 ==========

    /**
     * @brief 检查时间是否已同步
     * @return true - 已同步, false - 未同步
     */
    static bool isSynced() { return timeSynced; }

    /**
     * @brief 检查是否有有效时间
     * @return true - 有有效时间, false - 无有效时间
     */
    static bool hasValidTime() { return hasValidTimeFlag; }

    /**
     * @brief 获取设备运行时间
     * @return unsigned long - 设备运行时间（秒）
     */
    static unsigned long getUptimeSeconds() { return millis() / 1000; }

private:
    // ========== 内部状态 ==========

    static bool timeSynced; // 时间同步状态标志
    static unsigned long lastSyncTime; // 上次同步时的设备运行时间（毫秒）
    static unsigned long storedCurrentTime; // 存储的时间戳（秒）
    static bool hasValidTimeFlag; // 是否有有效时间的标志
    static long gmtOffset; // 可配置的时区偏移（秒）
    static int daylightOffset; // 夏令时偏移（秒）

    // ========== 私有方法 ==========

    /**
     * @brief 尝试获取本地时间
     * @param timeInfo 输出的时间结构体
     * @param timeoutMs 超时时间（毫秒）
     * @return true - 获取成功, false - 获取失败
     */
    static bool tryGetLocalTime(tm &timeInfo, int timeoutMs = 5000);

    /**
     * @brief 存储时间到内部变量
     * @param time 要存储的时间戳（秒）
     */
    static void storeTime(unsigned long time);

    // ========== 私有常量 ==========

    static constexpr int SYNC_TIMEOUT_MS = 10000; // 同步超时时间10秒
    static constexpr const char *DEFAULT_TIME_STRING = "1970-01-01 00:00:00"; // 默认时间字符串
};

#endif // TIME_TOOLS_H
