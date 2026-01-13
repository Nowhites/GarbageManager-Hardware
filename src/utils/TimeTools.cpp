#include "utils/TimeTools.h"

// ========== 静态成员初始化 ==========

bool TimeTools::timeSynced = false; // 初始状态：未同步
unsigned long TimeTools::lastSyncTime = 0; // 初始值：0
unsigned long TimeTools::storedCurrentTime = 0; // 初始值：0
bool TimeTools::hasValidTimeFlag = false; // 初始状态：无有效时间
long TimeTools::gmtOffset = DEFAULT_GMT_OFFSET; // 使用默认时区
int TimeTools::daylightOffset = DEFAULT_DAYLIGHT_OFFSET; // 无夏令时

// ========== 核心公共接口实现 ==========

/**
 * @brief 设置时区偏移
 * @param gmtOffset 时区偏移（秒），如GMT+8为8*3600
 */
void TimeTools::setTimeZone(const long gmtOffset) {
    TimeTools::gmtOffset = gmtOffset; // 更新静态成员
    Serial.printf("时区已设置为: GMT+%ld 小时\n", gmtOffset / 3600);
}

/**
 * @brief 同步网络时间
 * @return true - 同步成功, false - 同步失败
 *
 * 步骤：
 * 1. 配置NTP服务器和时区
 * 2. 尝试获取本地时间
 * 3. 成功则存储时间并更新状态
 */
bool TimeTools::syncTime() {
    Serial.println("正在同步时间...");

    // 配置NTP服务器和时区
    // 参数说明：时区偏移，夏令时偏移，NTP服务器1，NTP服务器2，NTP服务器3
    configTime(gmtOffset, daylightOffset, NTP_SERVERS[0], NTP_SERVERS[1], NTP_SERVERS[2]);

    // 尝试获取本地时间
    tm timeInfo{};
    if (!tryGetLocalTime(timeInfo, SYNC_TIMEOUT_MS)) {
        Serial.println("时间同步失败");
        timeSynced = false;
        return false;
    }

    // 同步成功，转换时间结构体为时间戳并存储
    const time_t currentTime = mktime(&timeInfo);
    storeTime(currentTime);

    // 显示同步结果
    char timeStr[64];
    strftime(timeStr, sizeof(timeStr), "%Y-%m-%d %H:%M:%S", &timeInfo);
    Serial.printf("时间同步成功: %s\n", timeStr);

    // 更新同步状态
    timeSynced = true;
    lastSyncTime = millis(); // 记录同步时的设备运行时间
    return true;
}

/**
 * @brief 使用启动时间戳同步时间（带DataManager集成）
 * @param startupTimestamp 项目启动时的基准时间戳
 * @return true - NTP同步成功, false - NTP同步失败（使用启动时间）
 *
 * 策略：优先使用NTP同步，失败则使用启动时间+设备运行时间
 */
bool TimeTools::syncTimeWithDataManager(const unsigned long startupTimestamp) {
    if (syncTime()) {
        // 同步成功，设置当前时间到DataManager
        setCurrentTime(getCurrentTime());
        return true;
    } else {
        // 同步失败，使用启动时间
        Serial.println("时间同步失败，使用启动时间");
        const unsigned long startupTime = getStartupTimestamp(startupTimestamp);
        setCurrentTime(startupTime);
        return false;
    }
}

/**
 * @brief 获取基于启动时间的时间戳
 * @param baseTimestamp 项目启动时的基准时间戳
 * @return unsigned long - 基于启动时间计算出的当前时间戳
 *
 * 计算方式：启动时间戳 + 设备运行时间（转换为秒）
 */
unsigned long TimeTools::getStartupTimestamp(const unsigned long baseTimestamp) {
    // baseTimestamp是项目启动时的基准时间戳
    // 加上设备运行时间（秒）得到当前时间
    return baseTimestamp + (millis() / 1000);
}

/**
 * @brief 手动设置当前时间
 * @param timestamp 要设置的时间戳（秒）
 *
 * 用于手动设置时间，会标记为已同步状态
 */
void TimeTools::setCurrentTime(const unsigned long timestamp) {
    storeTime(timestamp);
    timeSynced = true; // 标记为已同步
    Serial.printf("时间已手动设置: %lu\n", timestamp);
}

/**
 * @brief 获取当前时间戳
 * @return unsigned long - 当前Unix时间戳（秒级）
 *
 * 获取策略：
 * 1. 如果有有效存储时间，使用存储时间
 *    - 如果已同步过，加上从上次同步到现在的偏移量
 * 2. 否则尝试实时获取系统时间
 * 3. 都失败则返回0
 */
unsigned long TimeTools::getCurrentTime() {
    // 如果有有效存储时间，使用它
    if (hasValidTimeFlag) {
        // 如果已同步，计算从存储时间到现在的偏移
        if (timeSynced && lastSyncTime > 0) {
            const unsigned long elapsedSeconds = (millis() - lastSyncTime) / 1000;
            return storedCurrentTime + elapsedSeconds;
        }
        return storedCurrentTime;
    }

    // 否则尝试获取实时时间
    tm timeInfo{};
    if (tryGetLocalTime(timeInfo)) {
        const unsigned long currentTime = mktime(&timeInfo);
        storeTime(currentTime);
        return currentTime;
    }

    return 0; // 获取失败，返回0
}

/**
 * @brief 格式化时间戳为字符串
 * @param timestamp 时间戳（秒），为0时使用当前时间
 * @return String - 格式化的时间字符串 (YYYY-MM-DD HH:MM:SS)
 *
 * 使用标准C库函数strftime进行格式化
 */
String TimeTools::formatTime(unsigned long timestamp) {
    // 如果timestamp为0，使用当前时间
    if (timestamp == 0) {
        timestamp = getCurrentTime();
        if (timestamp == 0) return DEFAULT_TIME_STRING;
    }

    // 使用系统函数格式化
    const time_t timeValue = timestamp;
    const tm *timeInfo = localtime(&timeValue);
    if (timeInfo) {
        char buffer[32];
        strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", timeInfo);
        return {buffer};
    }

    return DEFAULT_TIME_STRING; // 格式化失败，返回默认时间
}

/**
 * @brief 格式化存储的时间
 * @return String - 存储时间的格式化字符串，如未存储则返回提示
 */
String TimeTools::formatStoredTime() {
    return hasValidTimeFlag ? formatTime(storedCurrentTime) : "未存储时间";
}

// ========== 私有辅助函数实现 ==========

/**
 * @brief 尝试获取本地时间
 * @param timeInfo 输出的时间结构体
 * @param timeoutMs 超时时间（毫秒）
 * @return true - 获取成功, false - 获取失败
 *
 * 包装getLocalTime函数，增加超时控制和结构体初始化
 */
bool TimeTools::tryGetLocalTime(tm &timeInfo, const int timeoutMs) {
    memset(&timeInfo, 0, sizeof(tm)); // 初始化结构体
    return getLocalTime(&timeInfo, timeoutMs);
}

/**
 * @brief 存储时间到内部变量
 * @param time 要存储的时间戳（秒）
 *
 * 存储时间并标记有效时间标志，避免重复记录相同时间
 */
void TimeTools::storeTime(const unsigned long time) {
    storedCurrentTime = time;
    hasValidTimeFlag = true;

    // 简单日志输出，避免重复记录相同时间
    static unsigned long lastStoredTime = 0;
    if (time != lastStoredTime) {
        Serial.printf("时间已存储: %lu (%s)\n", time, formatTime(time).c_str());
        lastStoredTime = time;
    }
}
