#include <Arduino.h>
#include <WiFi.h>
#include <esp_sleep.h>

// 引入管理器类
#include "manager/ConfigManager.h"
#include "manager/DataManager.h"
#include "manager/WiFiManager.h"
#include "manager/ServerManager.h"
#include "driver/HC_SR04.h"
#include "driver/RGBLED.h"
#include "config/NetworkConfig.h"
#include "utils/TimeTools.h"

// ========== 全局变量声明 ==========
WiFiManager *wifiManager;
ServerManager *serverManager;
HC_SR04 ultrasonic;

// 时间管理变量
unsigned long lastSendTime = 0;
bool allowLightSleep = true;

// 配置常量
constexpr unsigned long SEND_DATA_INTERVAL = 30 * 60 * 1000; // 30分钟数据发送（毫秒）
uint64_t nextWakeupTimeUs = 0; // 下次唤醒时间（微秒）

// ========== 函数声明 ==========
void initializeSerial();

void initializeComponents();

bool connectToWiFi();

void handleWiFiConnection();

void handleWiFiFailure();

void fetchAndSetBinId();

void updateWiFiStatus();

bool shouldSendData();

void processSensorData();

void updateSystemStatus(BinConfig::Status status);

void sendSensorData(int capacity, BinConfig::Status status);

void calculateNextSleep();

void sleepNow();

// ========== 初始化函数 ==========
void setup() {
    initializeSerial();
    initializeComponents();

    // 尝试连接WiFi（连接失败也没关系，可以离线工作）
    Serial.println("尝试连接WiFi...");
    if (connectToWiFi()) {
        handleWiFiConnection();
    } else {
        handleWiFiFailure();
    }

    // 配置唤醒源
    esp_sleep_enable_timer_wakeup(1 * 1000000); // 初始设为1秒
    Serial.println("低功耗定时器唤醒已配置");

    // 初始化时间记录
    lastSendTime = millis();

    Serial.print("垃圾桶ID: ");
    Serial.println(ConfigManager::getInstance().getId());
    Serial.println("准备开始工作...");
    Serial.println("======================");
}

// ========== 主循环函数 ==========
void loop() {
    // 更新Wi-Fi状态（连接/断开显示）
    updateWiFiStatus();

    // 检查是否到达发送时间
    if (shouldSendData()) {
        processSensorData();
        lastSendTime = millis();
    }

    // 计算下次睡眠时间并执行睡眠
    calculateNextSleep();
    sleepNow();
}

// ========== 辅助函数实现 ==========

/**
 * @brief 初始化串口通信
 */
void initializeSerial() {
    Serial.begin(115200);
    delay(1000); // 等待串口初始化

    Serial.println("\n======================");
    Serial.println("智能垃圾桶系统启动");
    Serial.println("工作模式：30分钟采集一次");
    Serial.println("低功耗模式：Light-Sleep");
    Serial.println("======================");
}

/**
 * @brief 初始化各个组件
 */
void initializeComponents() {
    // 初始化管理器（ConfigManager会从Preferences读取ID）
    ConfigManager::getInstance().begin();
    dataManager.begin();
    dataManager.setServerUrl(ServerConfig::SERVER_URL);

    // 获取管理器实例
    wifiManager = WiFiManager::getInstance();
    serverManager = ServerManager::getInstance();

    // 初始化传感器和LED
    ultrasonic.setup();

    // 根据是否有有效ID设置LED状态
    if (ConfigManager::getInstance().getId() > 0) {
        RGBLED::getInstance()->showGreen();
    } else {
        RGBLED::getInstance()->showRed(); // 无有效ID时显示红色
    }

    Serial.println("系统初始化完成");
}

/**
 * @brief 连接WiFi网络
 * @return true 连接成功, false 连接失败
 */
bool connectToWiFi() {
    return WiFiManager::connectWiFi();
}

/**
 * @brief 处理WiFi连接成功的情况
 */
void handleWiFiConnection() {
    Serial.print("WiFi连接成功，IP地址: ");
    Serial.println(WiFi.localIP());

    ConfigManager::getInstance().setIsOnline(true);

    // 同步时间（如果需要）
    TimeTools::syncTimeWithDataManager(0);

    // 只有ID无效时才从服务器获取
    if (ConfigManager::getInstance().getId() <= 0) {
        fetchAndSetBinId();
    } else {
        Serial.println("使用本地存储的垃圾桶ID");
    }

    // 发送离线期间存储的数据（如果有）
    dataManager.sendOfflineData();
}

/**
 * @brief 处理WiFi连接失败的情况
 */
void handleWiFiFailure() {
    Serial.println("WiFi连接失败，进入离线模式");
    ConfigManager::getInstance().setIsOnline(false);

    // 离线时显示红色
    RGBLED::getInstance()->showRed();

    // 使用默认时间
    const unsigned long startupTime = TimeTools::getStartupTimestamp(0);
    TimeTools::setCurrentTime(startupTime);
}

/**
 * @brief 从服务器获取并设置垃圾桶ID
 * 注意：只在首次使用或ID无效时调用
 */
void fetchAndSetBinId() {
    // 先检查是否已有有效ID
    int currentId = ConfigManager::getInstance().getId();
    if (currentId > 0) {
        Serial.print("已有有效ID: ");
        Serial.println(currentId);
        return;
    }

    Serial.println("无有效垃圾桶ID，从服务器请求...");

    // 只在WiFi连接时才尝试获取
    if (WiFiManager::isConnected()) {
        const int newId = DataManager::fetchBinIdFromServer();

        if (newId > 0) {
            ConfigManager::getInstance().setId(newId); // 会自动保存到Preferences
            Serial.print("成功设置垃圾桶ID: ");
            Serial.println(newId);
            RGBLED::getInstance()->showGreen();
        } else {
            Serial.println("获取垃圾桶ID失败，保持临时状态");
        }
    } else {
        Serial.println("WiFi未连接，无法获取ID");
    }
}

/**
 * @brief 更新WiFi状态显示
 */
void updateWiFiStatus() {
    const bool wifiConnected = WiFiManager::isConnected();
    const bool isOnline = ConfigManager::getInstance().isOnline();

    if (wifiConnected != isOnline) {
        ConfigManager::getInstance().setIsOnline(wifiConnected);

        // 只更新显示，不进行其他操作
        if (wifiConnected) {
            Serial.println("WiFi已连接");
        } else {
            Serial.println("WiFi已断开");
        }
    }
}

/**
 * @brief 判断是否应该发送数据
 * @return true 应该发送, false 不应该发送
 */
bool shouldSendData() {
    // 防止millis()溢出处理
    unsigned long currentMillis = millis();
    unsigned long elapsed = (currentMillis >= lastSendTime)
                                ? (currentMillis - lastSendTime)
                                : (0xFFFFFFFF - lastSendTime + currentMillis);

    return elapsed >= SEND_DATA_INTERVAL;
}

/**
 * @brief 处理传感器数据
 */
void processSensorData() {
    // 禁止睡眠，确保测量和发送过程稳定
    allowLightSleep = false;

    Serial.println("======================");
    Serial.println("[任务] 开始数据采集");

    // 测量距离
    const float distance = ultrasonic.measureDistance();
    Serial.print("测量距离: ");
    Serial.print(distance);
    Serial.println(" cm");

    // 计算容量百分比
    const int capacity = ultrasonic.calculateCapacity(distance);
    ConfigManager::getInstance().setCapacity(capacity);
    Serial.print("容量百分比: ");
    Serial.print(capacity);
    Serial.println("%");

    // 判断状态
    const bool wifiConnected = WiFiManager::isConnected();
    const BinConfig::Status status = ultrasonic.determineStatus(capacity, wifiConnected);
    ConfigManager::getInstance().setStatus(status);

    // 更新系统状态显示
    updateSystemStatus(status);

    // 发送数据
    sendSensorData(capacity, status);

    Serial.println("[任务] 数据采集完成");
    Serial.println("======================");

    // 恢复允许睡眠
    allowLightSleep = true;
}

/**
 * @brief 更新系统状态显示
 */
void updateSystemStatus(const BinConfig::Status status) {
    Serial.print("状态: ");

    // 更新LED显示
    switch (status) {
        case BinConfig::STATUS_NORMAL:
            Serial.println("正常");
            RGBLED::getInstance()->showGreen();
            break;
        case BinConfig::STATUS_OVERFLOW:
            Serial.println("溢出");
            RGBLED::getInstance()->showYellow();
            break;
        case BinConfig::STATUS_OFFLINE:
            Serial.println("离线");
            RGBLED::getInstance()->showRed();
            break;
        default:
            Serial.println("未知状态");
            RGBLED::getInstance()->showRed();
            break;
    }
}

/**
 * @brief 发送传感器数据
 */
void sendSensorData(const int capacity, const BinConfig::Status status) {
    Serial.println("发送数据到服务器...");

    // 获取垃圾桶ID
    int binId = ConfigManager::getInstance().getId();
    if (binId <= 0) {
        Serial.println("错误：无有效垃圾桶ID，数据无法发送");
        return;
    }

    const bool success = dataManager.sendData(binId, capacity, status);

    if (success) {
        Serial.println("数据发送成功");
    } else {
        if (WiFiManager::isConnected()) {
            Serial.println("在线发送失败，数据已本地存储");
        } else {
            Serial.println("离线存储成功，待WiFi连接后重发");
        }
    }
}

/**
 * @brief 计算到下次任务的睡眠时间
 */
void calculateNextSleep() {
    unsigned long currentMillis = millis();
    unsigned long timeToSend;

    // 计算距离下次发送还有多久（考虑溢出）
    if (currentMillis >= lastSendTime) {
        timeToSend = SEND_DATA_INTERVAL - (currentMillis - lastSendTime);
    } else {
        // 处理millis()溢出
        timeToSend = SEND_DATA_INTERVAL - (0xFFFFFFFF - lastSendTime + currentMillis);
    }

    // 确保至少睡眠1秒，最多30分钟
    timeToSend = constrain(timeToSend, 1000, SEND_DATA_INTERVAL);

    // 如果Wi-Fi断开，缩短睡眠时间以便重连尝试
    if (!WiFiManager::isConnected()) {
        timeToSend = min(timeToSend, static_cast<unsigned long>(60) * 1000); // 最多睡1分钟
    }

    nextWakeupTimeUs = timeToSend * 1000; // 转为微秒

    Serial.print("[睡眠] 下次采集: ");
    Serial.print(timeToSend / 1000);
    Serial.println(" 秒后");
}

/**
 * @brief 执行睡眠
 */
void sleepNow() {
    if (allowLightSleep) {
        // 配置唤醒时间
        esp_sleep_enable_timer_wakeup(nextWakeupTimeUs);

        // 可选：在睡眠前关闭不必要的外设
        // ultrasonic.sleepMode(); // 如果传感器支持睡眠模式

        Serial.print("进入Light-Sleep，");
        Serial.print(nextWakeupTimeUs / 1000000);
        Serial.println(" 秒后唤醒...");

        // 进入睡眠
        esp_light_sleep_start();

        // 唤醒后的处理
        Serial.println("系统唤醒");

        // 唤醒后如果Wi-Fi断开，尝试重连
        if (!WiFiManager::isConnected()) {
            Serial.println("尝试重新连接WiFi...");
            WiFiManager::connectWiFi();
        }
    } else {
        // 不允许睡眠时的短暂延迟
        delay(100);
    }
}
