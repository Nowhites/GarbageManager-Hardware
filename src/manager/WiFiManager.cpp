#include <WiFi.h>  // ESP32 WiFi库

#include "manager/WiFiManager.h"
#include "config/NetworkConfig.h"  // 网络配置，包含WiFi SSID和密码
#include "driver/RGBLED.h"         // RGB LED控制，用于状态指示

// ========== 构造函数实现 ==========

/**
 * @brief 私有构造函数实现
 *
 * 使用默认实现，WiFi连接的具体初始化在connectWiFi()方法中执行
 */
WiFiManager::WiFiManager() = default;

// ========== 析构函数实现 ==========

/**
 * @brief 析构函数实现
 *
 * 销毁WiFiManager实例时自动断开WiFi连接，清理网络资源
 * 确保程序结束时不会保持网络连接
 */
WiFiManager::~WiFiManager() {
    // 析构时断开WiFi连接，避免资源泄漏
    disconnectWiFi();
}

// ========== 静态成员变量初始化 ==========

/**
 * @brief 静态单例指针初始化
 *
 * 初始化为nullptr，表示尚未创建实例
 * 这是懒汉式单例模式的关键，实例在首次调用getInstance()时创建
 */
WiFiManager *WiFiManager::instance = nullptr;

// ========== 单例访问接口实现 ==========

/**
 * @brief 获取单例实例
 * @return WiFiManager* 单例对象的指针
 *
 * 实现懒汉式单例模式：
 * 1. 检查instance是否为nullptr
 * 2. 如果是nullptr，创建新的WiFiManager实例
 * 3. 返回实例指针
 *
 * 注意：这不是线程安全的，但在ESP32单线程环境中足够使用
 */
WiFiManager *WiFiManager::getInstance() {
    // 检查是否已创建实例
    if (instance == nullptr) {
        // 首次调用，创建新实例
        instance = new WiFiManager();
    }
    // 返回已存在的实例
    return instance;
}

// ========== 单例清理方法实现 ==========

/**
 * @brief 删除单例实例
 *
 * 手动清理单例实例，释放内存资源
 * 在程序结束或需要完全重置WiFi管理器时调用
 * 注意：调用此方法后，再次调用getInstance()会创建新实例
 */
void WiFiManager::deleteInstance() {
    if (instance != nullptr) {
        delete instance; // 释放实例内存
        instance = nullptr; // 重置指针，避免悬空指针
    }
}

// ========== WiFi连接管理方法实现 ==========

/**
 * @brief 连接WiFi网络
 * @return true 连接成功，false 连接失败
 *
 * 连接过程：
 * 1. 检查是否已连接WiFi
 * 2. 设置WiFi模式为站模式（STA）
 * 3. 使用配置的SSID和密码开始连接
 * 4. 等待连接，带超时机制
 * 5. 根据连接结果更新状态指示
 *
 * 连接成功：显示黄灯（表示WiFi已连接但服务器可能未连接）
 * 连接失败：显示红灯（表示网络连接失败）
 */
bool WiFiManager::connectWiFi() {
    // 步骤1：检查是否已连接WiFi
    if (isConnected()) {
        // 已连接，显示黄灯并返回true
        RGBLED::getInstance()->showYellow();
        return true;
    }

    // 记录连接开始时间，用于超时控制
    unsigned long connectionStartTime = millis();

    // 步骤2：设置为站模式（STA） - 设备作为客户端连接路由器
    WiFiClass::mode(WIFI_STA);

    // 步骤3：使用配置的SSID和密码开始连接
    WiFi.begin(WiFiConfig::ssid, WiFiConfig::password);

    // 步骤4：等待连接，带超时机制
    while (!isConnected()) {
        // 检查是否超时
        if (millis() - connectionStartTime > WiFiConfig::CONNECTION_TIMEOUT) {
            // 连接超时，显示红灯并返回false
            RGBLED::getInstance()->showRed();
            return false;
        }

        // 短暂延迟，避免占用太多CPU资源
        delay(100);
    }

    // 步骤5：连接成功，显示黄灯
    // 注意：这里显示黄灯表示WiFi已连接，但服务器连接可能尚未建立
    RGBLED::getInstance()->showYellow();
    return true;
}

/**
 * @brief 判断WiFi是否已连接
 * @return true 已连接，false 未连接
 *
 * 使用WiFi库的status()方法检查连接状态
 * WL_CONNECTED表示已成功连接到WiFi网络
 */
bool WiFiManager::isConnected() {
    return WiFiClass::status() == WL_CONNECTED;
}

/**
 * @brief 断开WiFi连接
 *
 * 断开过程：
 * 1. 调用WiFi.disconnect()断开连接
 * 2. 参数true表示清除保存的WiFi凭据
 * 3. 短暂延迟确保断开完成
 * 4. 显示红灯表示网络未连接
 */
void WiFiManager::disconnectWiFi() {
    // 断开WiFi连接，true参数表示清除保存的凭据
    WiFi.disconnect(true);

    // 短暂延迟，确保断开操作完成
    delay(100);

    // 显示红灯，表示网络未连接
    RGBLED::getInstance()->showRed();
}

/**
 * @brief WiFi重连
 * @return true 重连成功，false 重连失败
 *
 * 重连策略：
 * 1. 断开当前WiFi连接
 * 2. 等待1秒，让网络设备重置
 * 3. 尝试重新连接
 *
 * 用于处理网络中断后的恢复
 */
bool WiFiManager::reconnectWifi() {
    // 步骤1：断开当前连接
    disconnectWiFi();

    // 步骤2：等待1秒，让网络设备有足够时间重置
    delay(1000);

    // 步骤3：尝试重新连接
    return connectWiFi();
}
