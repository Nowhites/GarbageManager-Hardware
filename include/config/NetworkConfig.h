#ifndef NETWORK_CONFIG_H
#define NETWORK_CONFIG_H


// 默认WiFi配置
namespace WiFiConfig {
    static constexpr const char *ssid = "EAH"; // WiFi名称
    static constexpr const char *password = "0d000721"; // WiFi密码
    static constexpr unsigned long CONNECTION_TIMEOUT = 20000; // 超时重连时间
    static constexpr short MAX_RECONNECT_COUNT = 20; // 最大重连次数
}

// 服务器配置
namespace ServerConfig {
    static constexpr const char *serverIP = "192.168.154.128"; // 服务器IP地址
    static constexpr int serverPort = 8080; // 服务器端口
    static constexpr unsigned long CONNECTION_TIMEOUT = 10000; // 服务器连接超时时间
    static constexpr short MAX_RECONNECT_COUNT = 5; // 最大重连次数
    static constexpr unsigned long SEND_INTERVAL = 2000; // 发送时间间隔
    // 数据发送到端口
    const String SERVER_URL = "http://" + String(serverIP) + ":" +
                              String(serverPort) + "/api/update"; //

    // 获取ID
    const String ID_REQUEST_URL = "http://" + String(serverIP) + ":" +
                                  String(serverPort) + "/api/bins/assign-id"; // 获取ID地址
}

#endif
