#ifndef CONFIG_MANAGER_H
#define CONFIG_MANAGER_H

#include <Arduino.h>
#include <Preferences.h>  // ESP32非易失性存储库，用于保存配置到Flash

/**
 * @brief 垃圾桶配置命名空间
 *
 * 定义垃圾桶的状态枚举，用于表示垃圾桶的当前工作状态
 */
namespace BinConfig {
    enum Status {
        STATUS_NORMAL = 0, // 正常状态：垃圾桶正常工作
        STATUS_OVERFLOW = 1, // 溢出状态：垃圾桶已满或接近满
        STATUS_OFFLINE = 2 // 离线状态：网络连接断开
    };
}

/**
 * @brief 配置管理器类（单例模式）
 *
 * 负责管理垃圾桶的所有配置信息，包括：
 * 1. 垃圾桶ID（断电保存）
 * 2. 当前状态（实时状态，断电不保存）
 * 3. 当前容量百分比（实时数据，断电不保存）
 * 4. 在线状态（实时状态，断电不保存）
 *
 * 设计模式：单例模式，确保整个系统中只有一个配置管理器实例
 * 存储方式：使用ESP32的Preferences库将关键配置保存到Flash中
 */
class ConfigManager {
private:
    // ========== 单例模式相关 ==========

    /**
     * @brief 静态单例指针
     *
     * 存储唯一实例的指针，初始化为nullptr
     * 采用懒汉式单例模式，首次调用getInstance()时创建实例
     */
    static ConfigManager *instance;

    // ========== 存储相关 ==========

    /**
     * @brief Preferences对象
     *
     * 用于读写Flash存储，提供键值对形式的持久化存储
     * 支持断电保存，适合存储配置信息
     */
    Preferences prefs;

    // ========== 存储常量定义 ==========

    /**
     * @brief 配置命名空间
     *
     * 在Preferences中用于区分不同应用的配置
     * 相当于配置文件的分组名称
     */
    static constexpr const char *NAMESPACE = "bin_config";

    /**
     * @brief 垃圾桶ID的存储键名
     *
     * 在Preferences中用于存储和读取垃圾桶ID的键名
     */
    static constexpr const char *KEY_ID = "bin_id";

    // ========== 配置数据结构 ==========

    /**
     * @brief 配置数据结构体
     *
     * 存储所有配置数据，分为：
     * 1. 持久化数据：需要保存到Flash中的数据（如垃圾桶ID）
     * 2. 运行时数据：仅在内存中保存的实时状态数据
     */
    struct ConfigData {
        int id; // 垃圾桶ID（持久化数据）
        BinConfig::Status status; // 当前状态（运行时数据）
        int capacity; // 当前容量百分比（运行时数据，0-100）
        bool isOnline; // 是否在线（运行时数据）
    } data{}; // 使用{}进行值初始化，确保所有成员有默认值

    // ========== 私有构造函数 ==========

    /**
     * @brief 私有构造函数
     *
     * 防止外部直接实例化，确保只能通过getInstance()获取实例
     * 初始化配置数据的默认值
     */
    ConfigManager();

public:
    // ========== 禁用复制和赋值 ==========

    /**
     * @brief 删除拷贝构造函数
     *
     * 防止通过拷贝创建新实例，确保单例唯一性
     */
    ConfigManager(const ConfigManager &) = delete;

    /**
     * @brief 删除赋值运算符
     *
     * 防止通过赋值创建新实例，确保单例唯一性
     */
    ConfigManager &operator=(const ConfigManager &) = delete;

    // ========== 单例访问接口 ==========

    /**
     * @brief 获取单例实例
     * @return ConfigManager& 单例对象的引用
     *
     * 实现懒汉式单例模式，首次调用时创建实例
     */
    static ConfigManager &getInstance();

    // ========== 初始化方法 ==========

    /**
     * @brief 初始化配置管理器
     *
     * 从Flash中加载已保存的配置，必须在其他方法调用前执行
     */
    void begin();

    // ========== 配置获取方法 ==========

    /**
     * @brief 获取垃圾桶ID
     * @return int 垃圾桶ID，未设置时返回-1
     */
    int getId() const { return data.id; }

    /**
     * @brief 获取当前状态
     * @return BinConfig::Status 垃圾桶状态枚举值
     */
    BinConfig::Status getStatus() const { return data.status; }

    /**
     * @brief 获取当前容量百分比
     * @return int 容量百分比（0-100）
     */
    int getCapacity() const { return data.capacity; }

    /**
     * @brief 获取在线状态
     * @return true 在线，false 离线
     */
    bool isOnline() const { return data.isOnline; }

    // ========== 配置设置方法 ==========

    /**
     * @brief 设置垃圾桶ID
     * @param newId 新的垃圾桶ID
     * @return true 设置成功，false 设置失败或ID未改变
     *
     * 设置ID后会立即保存到Flash中，确保断电不丢失
     */
    bool setId(int newId);

    /**
     * @brief 设置垃圾桶状态
     * @param newStatus 新的状态枚举值
     *
     * 仅更新内存中的状态，不会保存到Flash
     */
    void setStatus(const BinConfig::Status newStatus) { data.status = newStatus; }

    /**
     * @brief 设置容量百分比
     * @param newCapacity 新的容量百分比
     *
     * 自动限制在0-100范围内，仅更新内存中的容量
     */
    void setCapacity(const int newCapacity) {
        data.capacity = constrain(newCapacity, 0, 100);
    }

    /**
     * @brief 设置在线状态
     * @param online 在线状态（true在线，false离线）
     *
     * 仅更新内存中的在线状态
     */
    void setIsOnline(const bool online) { data.isOnline = online; }

    // ========== 持久化方法 ==========

    /**
     * @brief 保存所有配置到Flash
     * @return true 保存成功，false 保存失败
     *
     * 将需要持久化的数据保存到Flash中
     * 注意：仅保存配置数据，不保存实时状态数据
     */
    bool saveAll();

    /**
     * @brief 从Flash加载所有配置
     * @return true 加载成功（ID有效），false 加载失败或ID无效
     *
     * 从Flash中加载所有已保存的配置数据
     */
    bool loadAll();

    /**
     * @brief 重置为默认值
     *
     * 清除所有内存中的配置数据，并清空Flash中的配置
     * 用于恢复出厂设置
     */
    void resetToDefaults();

private:
    // ========== 私有辅助方法 ==========

    /**
     * @brief 加载垃圾桶ID
     *
     * 从Preferences中加载垃圾桶ID，如果未设置则使用默认值-1
     */
    void loadId();
};

#endif // CONFIG_MANAGER_H
