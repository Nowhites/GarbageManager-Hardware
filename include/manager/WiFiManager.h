#ifndef WIFIMANAGER_H
#define WIFIMANAGER_H

/**
 * @brief WiFi管理器类（单例模式）
 *
 * 负责管理与WiFi网络的连接，包括：
 * 1. 连接配置的WiFi网络
 * 2. 检测WiFi连接状态
 * 3. 断开和重新连接WiFi
 * 4. 管理WiFi连接的生命周期
 *
 * 采用单例设计模式，确保系统中只有一个WiFi管理器实例
 * 配合RGB LED提供可视化连接状态反馈
 * 提供超时重连和错误处理机制
 */
class WiFiManager {
private:
    // ========== 私有构造函数和析构函数 ==========

    /**
     * @brief 私有构造函数
     *
     * 防止外部直接实例化，确保只能通过getInstance()获取实例
     * 使用默认实现，不执行特殊初始化
     */
    WiFiManager();

    /**
     * @brief 私有析构函数
     *
     * 销毁实例时自动断开WiFi连接，清理资源
     */
    ~WiFiManager();

    // ========== 静态单例实例指针 ==========

    /**
     * @brief 静态单例实例指针
     *
     * 存储唯一实例的指针，初始化为nullptr
     * 采用懒汉式单例模式，首次调用getInstance()时创建实例
     */
    static WiFiManager *instance;

public:
    // ========== 单例访问接口 ==========

    /**
     * @brief 获取单例实例
     * @return WiFiManager* 单例对象的指针
     *
     * 实现懒汉式单例模式：
     * 1. 首次调用时创建实例
     * 2. 后续调用返回已存在的实例
     */
    static WiFiManager *getInstance();

    // ========== 禁用复制和赋值 ==========

    /**
     * @brief 删除拷贝构造函数
     * 防止通过拷贝创建新实例，确保单例唯一性
     */
    WiFiManager(const WiFiManager &) = delete;

    /**
     * @brief 删除赋值运算符
     * 防止通过赋值创建新实例，确保单例唯一性
     */
    WiFiManager &operator=(const WiFiManager &) = delete;

    // ========== 单例清理方法 ==========

    /**
     * @brief 删除单例实例（可选，用于清理资源）
     *
     * 手动清理单例实例，释放内存资源
     * 主要用于程序结束时或需要重置WiFi管理器时
     */
    static void deleteInstance();

    // ========== WiFi连接管理方法 ==========

    /**
     * @brief 连接WiFi网络
     * @return true 连接成功，false 连接失败
     *
     * 使用配置的SSID和密码连接WiFi网络
     * 包含超时机制和连接状态指示
     */
    static bool connectWiFi();

    /**
     * @brief 判断WiFi是否已连接
     * @return true 已连接，false 未连接
     *
     * 检查WiFi的连接状态
     * 使用WiFi库的status()方法
     */
    static bool isConnected();

    /**
     * @brief 断开WiFi连接
     *
     * 断开当前WiFi连接并清除保存的凭据
     * 断开后显示红灯，表示网络未连接
     */
    static void disconnectWiFi();

    /**
     * @brief WiFi重连
     * @return true 重连成功，false 重连失败
     *
     * 断开当前连接后尝试重新连接
     * 包含连接超时处理
     */
    static bool reconnectWifi();
};

#endif // WIFIMANAGER_H
