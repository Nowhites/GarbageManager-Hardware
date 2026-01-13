#include "manager/ServerManager.h"
#include "driver/RGBLED.h"           // RGB LED控制，用于状态指示
#include "config/NetworkConfig.h"    // 网络配置，包含服务器地址和连接参数

// ========== 静态成员变量初始化 ==========

/**
 * @brief 静态单例指针初始化
 *
 * 初始化为nullptr，表示尚未创建实例
 * 这是懒汉式单例模式的关键，实例在首次调用getInstance()时创建
 */
ServerManager *ServerManager::instance = nullptr;

// ========== 构造函数实现 ==========

/**
 * @brief 私有构造函数实现
 *
 * 初始化WiFiClient的连接超时时间
 * 从NetworkConfig.h中读取配置的超时值
 *
 * 注意：此构造函数仅在getInstance()中调用一次
 */
ServerManager::ServerManager() {
    // 设置客户端连接超时时间（毫秒）
    client.setTimeout(ServerConfig::CONNECTION_TIMEOUT);
}

// ========== 单例访问接口实现 ==========

/**
 * @brief 获取单例实例
 * @return ServerManager* 单例对象的指针
 *
 * 实现懒汉式单例模式：
 * 1. 检查instance是否为nullptr
 * 2. 如果是nullptr，创建新的ServerManager实例
 * 3. 返回实例指针
 *
 * 注意：这不是线程安全的，但在ESP32单线程环境中足够使用
 */
ServerManager *ServerManager::getInstance() {
    // 检查是否已创建实例
    if (instance == nullptr) {
        // 首次调用，创建新实例
        instance = new ServerManager();
    }
    // 返回已存在的实例
    return instance;
}

// ========== 连接管理方法实现 ==========

/**
 * @brief 连接到服务器
 * @return true 连接成功，false 连接失败
 *
 * 连接过程：
 * 1. 检查是否正在连接中（防止重复连接）
 * 2. 检查是否已连接（避免重复连接）
 * 3. 设置连接中标志
 * 4. 尝试连接到服务器
 * 5. 根据连接结果更新状态指示
 *
 * 连接成功：显示绿灯
 * 连接失败：保持原状态
 */
bool ServerManager::ConnectServer() {
    // 步骤1：检查是否正在连接中
    if (isConnecting) {
        // 正在连接中，直接返回false，防止重复连接
        return false;
    }

    // 步骤2：检查是否已连接
    if (client.connected()) {
        // 已连接，显示绿灯并返回true
        RGBLED::getInstance()->showGreen();
        return true;
    }

    // 步骤3：设置连接中标志
    isConnecting = true;

    // 步骤4：尝试连接服务器
    // 从NetworkConfig.h读取服务器IP和端口
    const bool connected = client.connect(
        ServerConfig::serverIP, // 服务器IP地址
        ServerConfig::serverPort // 服务器端口号
    );

    // 步骤5：清除连接中标志
    isConnecting = false;

    // 步骤6：根据连接结果处理
    if (connected) {
        // 连接成功，显示绿灯
        RGBLED::getInstance()->showGreen();
        return true;
    }

    // 连接失败，返回false（保持原LED状态）
    return false;
}

/**
 * @brief 判断是否已连接到服务器
 * @return true 已连接，false 未连接
 *
 * 直接调用WiFiClient的connected()方法
 * 此方法不会改变LED状态，仅用于状态检查
 */
bool ServerManager::isConnected() {
    return client.connected();
}

/**
 * @brief 重新连接服务器
 * @return true 重连成功，false 重连失败
 *
 * 重连策略：
 * 1. 断开当前连接
 * 2. 进行最多MAX_RECONNECT_COUNT次重连尝试
 * 3. 每次尝试间隔1秒
 * 4. 达到最大尝试次数后放弃重连
 *
 * 重连成功：显示绿灯
 * 重连失败：显示黄灯
 */
bool ServerManager::reConnectServer() {
    // 步骤1：断开当前连接
    DisConnect();

    int reconnectAttempts = 0; // 重连尝试次数计数器

    // 步骤2：尝试重连，最多尝试MAX_RECONNECT_COUNT次
    while (reconnectAttempts < ServerConfig::MAX_RECONNECT_COUNT) {
        // 尝试连接
        if (ConnectServer()) {
            // 连接成功，返回true
            return true;
        }

        // 连接失败，增加尝试次数
        reconnectAttempts++;

        // 如果还有剩余重连次数，等待1秒后继续尝试
        if (reconnectAttempts < ServerConfig::MAX_RECONNECT_COUNT) {
            delay(1000); // 等待1秒，避免频繁连接
        }
    }

    // 达到最大重连次数仍未连接成功，返回false
    return false;
}

/**
 * @brief 断开服务器连接
 *
 * 断开过程：
 * 1. 调用client.stop()断开TCP连接
 * 2. 显示黄灯，表示处于待机/断开状态
 *
 * 注意：断开连接后，需要重新调用ConnectServer()才能再次连接
 */
void ServerManager::DisConnect() {
    // 断开TCP连接
    client.stop();

    // 显示黄灯，表示连接已断开/待机状态
    RGBLED::getInstance()->showYellow();
}
