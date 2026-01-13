#include "manager/DataManager.h"
#include <WiFi.h>           // WiFi连接状态检查
#include <ArduinoJson.h>    // JSON处理
#include <HTTPClient.h>     // HTTP客户端

#include "config/NetworkConfig.h"  // 网络配置
#include "utils/TimeTools.h"       // 时间工具

// ========== 全局实例定义 ==========

/**
 * @brief 全局数据管理器实例定义
 *
 * 整个系统共享同一个数据管理器实例
 * 其他文件通过extern声明访问
 */
DataManager dataManager;

// ========== 初始化方法实现 ==========

/**
 * @brief 初始化数据管理器
 *
 * 步骤：
 * 1. 打开Preferences命名空间"bin_data"
 * 2. 从Flash加载离线数据计数
 * 3. 打印就绪信息
 */
void DataManager::begin() {
  // 打开Preferences命名空间（false表示读写模式）
  preferences.begin("bin_data", false);

  // 从Flash加载离线数据计数，默认值为0
  offlineCount = preferences.getInt("count", 0);

  Serial.print("DataManager 就绪，离线数据: ");
  Serial.println(offlineCount);
}

// ========== 数据发送方法实现 ==========

/**
 * @brief 发送数据（自动处理在线/离线）
 * @param binId 垃圾桶ID
 * @param capacity 容量百分比（0-100）
 * @param status 状态（0-2）
 * @return true 在线发送成功，false 离线存储或发送失败
 *
 * 执行流程：
 * 1. 验证输入数据有效性
 * 2. 生成JSON格式数据
 * 3. 检查WiFi连接状态
 * 4. 如果在线，尝试发送到服务器
 * 5. 如果发送成功返回true
 * 6. 如果发送失败或网络未连接，保存到离线存储并返回false
 */
bool DataManager::sendData(const int binId, const int capacity, const int status) {
  // 步骤1：验证数据有效性
  if (capacity < 0 || capacity > 100) {
    Serial.println("错误: 容量必须在0-100之间");
    return false;
  }

  if (status < 0 || status > 2) {
    Serial.println("错误: 状态必须是0,1,2");
    return false;
  }

  // 步骤2：生成JSON数据
  const String jsonData = createJson(binId, capacity, status);
  Serial.print("生成JSON: ");
  Serial.println(jsonData);

  // 步骤3：检查WiFi连接状态
  if (WiFiClass::status() == WL_CONNECTED) {
    // 步骤4：尝试在线发送
    if (sendToServer(jsonData)) {
      Serial.println("在线发送成功");
      return true;
    }
  }

  // 步骤5：在线发送失败或网络未连接，保存为离线数据
  Serial.println("网络未连接，存储为离线数据");
  saveToStorage(binId, capacity, status);
  return false;
}

// ========== 数据生成方法实现 ==========

/**
 * @brief 生成JSON格式数据
 * @param binId 垃圾桶ID
 * @param capacity 容量百分比
 * @param status 状态
 * @return String JSON格式字符串
 *
 * JSON结构：
 * {
 *   "bin_id": 123,
 *   "capacity": 75,
 *   "status": 1,
 *   "create_time": "2024-01-01 12:00:00",
 *   "timestamp": 1704067200
 * }
 */
String DataManager::createJson(const int binId, const int capacity, const int status) {
  JsonDocument doc; // ArduinoJson文档对象

  // 添加基本字段
  doc["bin_id"] = binId;
  doc["capacity"] = capacity;
  doc["status"] = status;

  // 获取当前时间戳
  unsigned long timestamp = TimeTools::getCurrentTime();

  // 如果当前时间无效（为0），使用基准时间
  if (timestamp == 0) {
    constexpr unsigned long BASE_TIMESTAMP_2024 = 1704067200UL; // 2024-01-01 00:00:00
    timestamp = BASE_TIMESTAMP_2024 + TimeTools::getUptimeSeconds();
  }

  // 格式化时间并添加到JSON
  doc["create_time"] = TimeTools::formatTime(timestamp);
  doc["timestamp"] = timestamp;

  // 序列化为JSON字符串
  String json;
  serializeJson(doc, json);
  return json;
}

// ========== 数据存储方法实现 ==========

/**
 * @brief 保存离线数据到Flash
 * @param binId 垃圾桶ID
 * @param capacity 容量百分比
 * @param status 状态
 *
 * 存储格式："binId|capacity|status|timestamp"
 * 存储策略：
 * 1. 最多存储20条离线数据，超过则丢弃
 * 2. 每条数据使用唯一键名"data0"、"data1"等
 * 3. 更新离线数据计数并保存到Flash
 */
void DataManager::saveToStorage(const int binId, const int capacity, const int status) {
  // 检查离线数据是否已满（最多20条）
  if (offlineCount >= 20) {
    Serial.println("离线存储已满，无法保存");
    return;
  }

  // 生成键名：data0, data1, data2...
  const String key = "data" + String(offlineCount);

  // 获取时间戳
  unsigned long timestamp = TimeTools::getCurrentTime();
  if (timestamp == 0) {
    // 如果无法获取当前时间，使用设备运行时间
    timestamp = TimeTools::getUptimeSeconds();
  }

  // 生成存储值：格式为"binId|capacity|status|timestamp"
  const String value = String(binId) + "|" + String(capacity) + "|" +
                       String(status) + "|" + String(timestamp);

  // 保存到Flash
  preferences.putString(key.c_str(), value);
  offlineCount++; // 增加计数
  preferences.putInt("count", offlineCount); // 保存新计数到Flash

  Serial.print("离线存储成功，当前数量: ");
  Serial.println(offlineCount);
}

// ========== 离线数据管理实现 ==========

/**
 * @brief 发送所有离线数据
 *
 * 执行流程：
 * 1. 检查WiFi连接状态
 * 2. 遍历所有离线数据
 * 3. 解析每条数据并生成JSON
 * 4. 尝试发送到服务器
 * 5. 发送成功则删除，失败则保留
 * 6. 重新整理存储空间并更新计数
 */
void DataManager::sendOfflineData() {
  // 检查WiFi连接
  if (WiFiClass::status() != WL_CONNECTED) {
    Serial.println("网络未连接，无法发送离线数据");
    return;
  }

  Serial.print("开始发送离线数据... ");
  Serial.print(offlineCount);
  Serial.println(" 条");

  int sentCount = 0; // 成功发送计数
  int unsentCount = 0; // 发送失败计数

  // 遍历所有离线数据
  for (int i = 0; i < offlineCount; i++) {
    String key = "data" + String(i);
    String value = preferences.getString(key.c_str(), "");

    // 跳过空值（可能已被删除）
    if (value.length() == 0) continue;

    // 解析离线数据：格式为"binId|capacity|status|timestamp"
    int pos1 = value.indexOf('|');
    int pos2 = value.indexOf('|', pos1 + 1);
    int pos3 = value.indexOf('|', pos2 + 1);

    // 检查解析结果
    if (pos1 == -1 || pos2 == -1 || pos3 == -1) continue;

    // 提取各个字段
    int binId = value.substring(0, pos1).toInt();
    int capacity = value.substring(pos1 + 1, pos2).toInt();
    int status = value.substring(pos2 + 1, pos3).toInt();
    unsigned long timestamp = value.substring(pos3 + 1).toInt();

    // 生成JSON
    JsonDocument doc;
    doc["bin_id"] = binId;
    doc["capacity"] = capacity;
    doc["status"] = status;
    doc["create_time"] = TimeTools::formatTime(timestamp);
    doc["timestamp"] = timestamp;

    String jsonData;
    serializeJson(doc, jsonData);

    // 尝试发送到服务器
    if (sendToServer(jsonData)) {
      sentCount++;
      // 标记为已发送（清空数据）
      preferences.putString(key.c_str(), "");
      Serial.print("✓ 离线数据发送成功: ID=");
      Serial.println(binId);
    } else {
      unsentCount++;
      Serial.print("✗ 发送失败: ID=");
      Serial.println(binId);
    }

    delay(200); // 短暂延迟，避免服务器压力过大
  }

  // 如果有数据发送成功，重新整理存储空间
  if (sentCount > 0) {
    int newIndex = 0;

    // 重新排列数据，移除已发送的空位
    for (int i = 0; i < offlineCount; i++) {
      String key = "data" + String(i);
      String value = preferences.getString(key.c_str(), "");

      if (value.length() > 0) {
        // 将有效数据移动到新位置
        String newKey = "data" + String(newIndex);
        preferences.putString(newKey.c_str(), value);
        newIndex++;
      }
    }

    // 清空多余的位置
    for (int i = newIndex; i < offlineCount; i++) {
      String key = "data" + String(i);
      preferences.putString(key.c_str(), "");
    }

    // 更新离线数据计数
    offlineCount = newIndex;
    preferences.putInt("count", offlineCount);

    Serial.print("已发送 ");
    Serial.print(sentCount);
    Serial.print(" 条数据，失败 ");
    Serial.print(unsentCount);
    Serial.print(" 条，剩余 ");
    Serial.print(offlineCount);
    Serial.println(" 条");
  }
}

/**
 * @brief 清空离线数据
 *
 * 清除所有存储的离线数据，包括计数和每条数据
 * 恢复出厂设置时使用
 */
void DataManager::clearOfflineData() {
  preferences.clear(); // 清除整个命名空间
  offlineCount = 0; // 重置计数
  Serial.println("离线数据已清空");
}

// ========== 网络通信方法实现 ==========

/**
 * @brief 发送单条数据到服务器
 * @param jsonData JSON格式数据字符串
 * @return true 发送成功，false 发送失败
 *
 * HTTP通信步骤：
 * 1. 检查服务器地址和WiFi连接
 * 2. 配置HTTP客户端
 * 3. 发送POST请求
 * 4. 处理响应
 */
bool DataManager::sendToServer(const String &jsonData) const {
  // 检查服务器地址是否设置
  if (serverUrl.isEmpty()) {
    Serial.println("错误: 服务器地址未设置");
    return false;
  }

  // 检查WiFi连接
  if (WiFiClass::status() != WL_CONNECTED) {
    Serial.println("WiFi未连接，无法发送数据");
    return false;
  }

  HTTPClient http;

  // 配置HTTP客户端
  http.setTimeout(5000); // 设置超时5秒
  http.setReuse(false); // 不使用连接复用

  Serial.print("发送数据到服务器: ");
  Serial.println(serverUrl);

  // 开始HTTP连接
  http.begin(serverUrl);

  // 设置HTTP头
  http.addHeader("Content-Type", "application/json");
  http.addHeader("Connection", "close"); // 每次请求后关闭连接

  // 发送POST请求
  int httpResponseCode = http.POST(jsonData);

  // 检查响应
  bool success = false;
  if (httpResponseCode > 0) {
    Serial.print("HTTP响应码: ");
    Serial.println(httpResponseCode);

    if (httpResponseCode == HTTP_CODE_OK) {
      success = true;
      String response = http.getString();
      Serial.print("服务器响应: ");
      Serial.println(response);
    } else {
      Serial.print("HTTP错误: ");
      Serial.println(HTTPClient::errorToString(httpResponseCode).c_str());
    }
  } else {
    Serial.print("HTTP请求失败: ");
    Serial.println(HTTPClient::errorToString(httpResponseCode).c_str());
  }

  // 结束HTTP连接
  http.end();
  return success;
}

// ========== 垃圾桶ID管理实现 ==========

/**
 * @brief 从服务器获取垃圾桶ID
 * @return int 成功返回正数ID，失败返回-1
 *
 * 向服务器发送空JSON请求获取垃圾桶ID
 * 服务器应返回包含垃圾桶ID的响应
 */
int DataManager::fetchBinIdFromServer() {
  // 检查WiFi连接
  if (WiFiClass::status() != WL_CONNECTED) {
    Serial.println("WiFi未连接，无法获取ID");
    return -1;
  }

  HTTPClient http;
  http.setTimeout(5000); // 设置超时5秒
  http.setReuse(false); // 不使用连接复用

  Serial.print("请求获取垃圾桶ID，URL: ");
  Serial.println(ServerConfig::ID_REQUEST_URL);

  // 开始HTTP连接
  http.begin(ServerConfig::ID_REQUEST_URL);
  http.addHeader("Content-Type", "application/json");
  http.addHeader("Connection", "close");

  // 发送空JSON请求
  const int httpResponseCode = http.POST("{}");
  int binId = -1;

  // 处理响应
  if (httpResponseCode == HTTP_CODE_OK) {
    const String response = http.getString();
    Serial.print("服务器响应: ");
    Serial.println(response);

    // 解析响应获取ID
    binId = parseBinIdFromResponse(response);

    if (binId > 0) {
      Serial.print("成功获取垃圾桶ID: ");
      Serial.println(binId);
    } else {
      Serial.println("从响应中解析ID失败");
    }
  } else {
    Serial.print("获取ID失败，HTTP响应码: ");
    Serial.println(httpResponseCode);
  }

  // 结束HTTP连接
  http.end();
  return binId;
}

/**
 * @brief 从服务器响应中解析垃圾桶ID
 * @param response 服务器响应字符串
 * @return int 成功返回正数ID，失败返回-1
 *
 * 支持多种JSON格式，按优先级尝试解析：
 * 1. {"success": true, "data": {"binId": 123}}
 * 2. {"binId": 123}
 * 3. {"id": 123}
 * 4. 直接返回数字字符串
 */
int DataManager::parseBinIdFromResponse(const String &response) {
  JsonDocument doc;
  const DeserializationError error = deserializeJson(doc, response);

  // 检查JSON解析是否成功
  if (error) {
    Serial.print("JSON解析失败: ");
    Serial.println(error.c_str());
    return -1;
  }

  // 格式1: {"success": true, "data": {"binId": 123}}
  if (doc["success"].is<bool>() && doc["success"] == true) {
    if (doc["data"].is<JsonObject>() && doc["data"]["binId"].is<int>()) {
      int id = doc["data"]["binId"];
      if (id > 0) return id;
    }
  }

  // 格式2: {"binId": 123}
  if (doc["binId"].is<int>()) {
    const int id = doc["binId"];
    if (id > 0) return id;
  }

  // 格式3: {"id": 123}
  if (doc["id"].is<int>()) {
    const int id = doc["id"];
    if (id > 0) return id;
  }

  // 格式4: 直接返回数字
  if (response.toInt() > 0) {
    return response.toInt();
  }

  // 所有格式都不匹配，返回失败
  return -1;
}
