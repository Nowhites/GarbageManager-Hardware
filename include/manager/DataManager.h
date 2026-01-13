#ifndef DATA_MANAGER_H
#define DATA_MANAGER_H

#include <Arduino.h>
#include <Preferences.h>  // ESP32非易失性存储库，用于保存离线数据到Flash

/**
 * @brief 数据管理器类
 *
 * 负责管理垃圾桶数据的发送和存储，包括：
 * 1. 在线发送数据到服务器
 * 2. 离线时保存数据到Flash
 * 3. 网络恢复时重发离线数据
 * 4. 从服务器获取垃圾桶ID
 *
 * 支持数据验证、JSON格式化和HTTP通信
 * 使用Preferences库将离线数据保存到Flash，确保断电不丢失
 */
class DataManager {
public:
    // ========== 初始化方法 ==========

    /**
     * @brief 初始化数据管理器
     *
     * 初始化Preferences存储，并加载已保存的离线数据计数
     * 必须在其他方法调用前执行
     */
    void begin();

    // ========== 数据发送方法 ==========

    /**
     * @brief 发送数据（自动处理在线/离线）
     * @param binId 垃圾桶ID
     * @param capacity 容量百分比（0-100）
     * @param status 状态（0-2，对应正常、溢出、离线）
     * @return true 在线发送成功，false 离线存储或发送失败
     *
     * 发送策略：
     * 1. 验证数据有效性
     * 2. 生成JSON格式数据
     * 3. 如果WiFi连接正常，尝试在线发送
     * 4. 如果在线发送失败或网络未连接，保存到离线存储
     */
    bool sendData(int binId, int capacity, int status);

    // ========== 服务器配置 ==========

    /**
     * @brief 设置服务器URL
     * @param url 服务器API地址
     */
    void setServerUrl(const String &url) { serverUrl = url; }

    // ========== 垃圾桶ID管理 ==========

    /**
     * @brief 从服务器获取垃圾桶ID
     * @return int 成功返回正数ID，失败返回-1
     *
     * 向服务器发送请求获取唯一的垃圾桶ID
     * 需要WiFi连接正常
     */
    static int fetchBinIdFromServer();

    /**
     * @brief 从服务器响应中解析垃圾桶ID
     * @param response 服务器响应字符串
     * @return int 成功返回正数ID，失败返回-1
     *
     * 支持多种JSON响应格式：
     * 1. {"success": true, "data": {"binId": 123}}
     * 2. {"binId": 123}
     * 3. {"id": 123}
     * 4. 直接返回数字字符串
     */
    static int parseBinIdFromResponse(const String &response);

    // ========== 离线数据管理 ==========

    /**
     * @brief 获取离线数据数量
     * @return int 离线数据条数
     */
    int getOfflineDataCount() const { return offlineCount; }

    /**
     * @brief 发送所有离线数据
     *
     * 当网络恢复时，尝试发送所有存储的离线数据到服务器
     * 发送成功后从存储中删除，失败则保留
     */
    void sendOfflineData();

    /**
     * @brief 清空离线数据
     *
     * 清除所有存储的离线数据，恢复出厂设置时使用
     */
    void clearOfflineData();

private:
    // ========== 数据生成方法 ==========

    /**
     * @brief 生成JSON格式数据
     * @param binId 垃圾桶ID
     * @param capacity 容量百分比
     * @param status 状态
     * @return String JSON格式字符串
     *
     * 包含字段：bin_id, capacity, status, create_time, timestamp
     * 使用ArduinoJson库生成
     */
    static String createJson(int binId, int capacity, int status);

    // ========== 数据存储方法 ==========

    /**
     * @brief 保存离线数据到Flash
     * @param binId 垃圾桶ID
     * @param capacity 容量百分比
     * @param status 状态
     *
     * 存储格式："binId|capacity|status|timestamp"
     * 最多存储20条离线数据，超过则丢弃
     */
    void saveToStorage(int binId, int capacity, int status);

    // ========== 网络通信方法 ==========

    /**
     * @brief 发送单条数据到服务器
     * @param jsonData JSON格式数据字符串
     * @return true 发送成功，false 发送失败
     *
     * 使用HTTP POST方法发送数据到服务器
     * 设置超时时间为5秒
     */
    bool sendToServer(const String &jsonData) const;

    // ========== 成员变量 ==========

    String serverUrl; // 服务器API地址
    Preferences preferences; // Preferences对象，用于Flash存储
    int offlineCount = 0; // 离线数据计数
};

/**
 * @brief 全局数据管理器实例声明
 *
 * 在DataManager.cpp中定义，其他文件通过extern引用
 * 简化多文件访问，避免多次实例化
 */
extern DataManager dataManager;

#endif // DATA_MANAGER_H
