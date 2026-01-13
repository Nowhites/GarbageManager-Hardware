#ifndef SERVERMANAGER_H
#define SERVERMANAGER_H

#include <WiFiClient.h>

/**
 * @brief 服务器管理器类（单例模式）
 *
 * 负责管理与服务器的TCP连接，包括：
 * 1. 建立和维护与服务器的连接
 * 2. 检测连接状态
 * 3. 断开连接和重新连接
 * 4. 提供连接状态指示
 *
 * 采用单例设计模式，确保系统中只有一个服务器连接实例
 * 使用WiFiClient进行TCP通信，适合需要持续连接的场景
 * 配合RGB LED提供可视化连接状态反馈
 */
class ServerManager {
private:
    WiFiClient client;           // WiFi客户端对象，用于TCP连接
    bool isConnecting = false;   // 连接状态标志，防止重复连接

    /**
     * @brief 私有构造函数
     *
     * 防止外部直接实例化，确保只能通过getInstance()获取实例
     * 初始化WiFiClient的超时设置
     */
    ServerManager();

    /**
     * @brief 静态单例实例指针
     *
     * 存储唯一实例的指针，初始化为nullptr
     * 采用懒汉式单例模式，首次调用getInstance()时创建实例
     */
    static ServerManager *instance;

public:
    // ========== 单例访问接口 ==========

    /**
     * @brief 获取单例实例
     * @return ServerManager* 单例对象的指针
     *
     * 实现懒汉式单例模式：
     * 1. 首次调用时创建实例
     * 2. 后续调用返回已存在的实例
     */
    static ServerManager *getInstance();

    // ========== 禁用复制和赋值 ==========

    /**
     * @brief 删除拷贝构造函数
     * 防止通过拷贝创建新实例，确保单例唯一性
     */
    ServerManager(const ServerManager &) = delete;

    /**
     * @brief 删除赋值运算符
     * 防止通过赋值创建新实例，确保单例唯一性
     */
    ServerManager &operator=(const ServerManager &) = delete;

    // ========== 连接管理方法 ==========

    /**
     * @brief 连接到服务器
     * @return true 连接成功，false 连接失败
     *
     * 连接到配置文件中指定的服务器IP和端口
     * 连接成功时显示绿灯，失败时保持原状态
     * 包含防重复连接机制
     */
    bool ConnectServer();

    /**
     * @brief 判断是否已连接到服务器
     * @return true 已连接，false 未连接
     *
     * 检查WiFiClient的连接状态
     * 可用于条件判断，避免在未连接状态下发送数据
     */
    bool isConnected();

    /**
     * @brief 重新连接服务器
     * @return true 重连成功，false 重连失败
     *
     * 断开当前连接后尝试重新连接
     * 支持最大重连次数配置，每次重连间隔1秒
     * 重连成功显示绿灯，失败显示黄灯
     */
    bool reConnectServer();

    /**
     * @brief 断开服务器连接
     *
     * 断开与服务器的TCP连接
     * 断开后显示黄灯，表示处于待机状态
     * 可用于手动断开连接或连接异常时清理资源
     */
    void DisConnect();
};

#endif // SERVERMANAGER_H