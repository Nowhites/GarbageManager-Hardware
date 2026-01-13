#include "manager/ConfigManager.h"

// ========== 静态成员初始化 ==========

/**
 * @brief 静态单例指针初始化
 *
 * 初始化为nullptr，表示尚未创建实例
 * 这是懒汉式单例模式的关键，实例在首次调用getInstance()时创建
 */
ConfigManager *ConfigManager::instance = nullptr;

// ========== 构造函数实现 ==========

/**
 * @brief 私有构造函数实现
 *
 * 初始化配置数据的默认值：
 * - 状态：正常（STATUS_NORMAL）
 * - 容量：0%（空）
 * - 在线状态：离线（false）
 * - ID：未初始化（在loadId()中设置）
 *
 * 注意：ID的初始值在loadId()中从Flash加载
 */
ConfigManager::ConfigManager() {
    // 初始化运行时数据的默认值
    data.status = BinConfig::STATUS_NORMAL; // 默认状态：正常
    data.capacity = 0; // 默认容量：0%（空）
    data.isOnline = false; // 默认在线状态：离线

    // ID将在begin()方法中通过loadId()从Flash加载
}

// ========== 单例访问接口实现 ==========

/**
 * @brief 获取单例实例
 * @return ConfigManager& 单例对象的引用
 *
 * 实现懒汉式单例模式：
 * 1. 检查instance是否为nullptr
 * 2. 如果是nullptr，创建新的ConfigManager实例
 * 3. 返回实例引用
 *
 * 注意：这不是线程安全的，但在ESP32单线程环境中足够使用
 */
ConfigManager &ConfigManager::getInstance() {
    // 检查是否已创建实例
    if (!instance) {
        // 首次调用，创建新实例
        instance = new ConfigManager();
    }
    // 返回已存在的实例的引用
    return *instance;
}

// ========== 初始化方法实现 ==========

/**
 * @brief 初始化配置管理器
 *
 * 从Flash中加载所有已保存的配置
 * 必须在其他配置操作方法之前调用，以确保配置已正确加载
 */
void ConfigManager::begin() {
    loadAll(); // 从Flash加载所有保存的配置
}

// ========== 配置设置方法实现 ==========

/**
 * @brief 设置垃圾桶ID
 * @param newId 新的垃圾桶ID
 * @return true 设置成功，false 设置失败或ID未改变
 *
 * 设置过程：
 * 1. 检查新ID是否与当前ID相同（相同则直接返回false）
 * 2. 打开Preferences命名空间（读写模式）
 * 3. 将新ID保存到Flash中
 * 4. 关闭Preferences命名空间
 * 5. 更新内存中的ID值
 *
 * 注意：此操作会立即写入Flash，确保断电不丢失
 */
bool ConfigManager::setId(int newId) {
    // 检查新ID是否与当前ID相同
    if (data.id == newId) return false;

    // 打开Preferences命名空间（false表示读写模式）
    if (prefs.begin(NAMESPACE, false)) {
        // 将ID保存到Flash中
        bool success = prefs.putInt(KEY_ID, newId);

        // 关闭Preferences命名空间
        prefs.end();

        // 如果保存成功，更新内存中的ID值
        if (success) {
            data.id = newId;
            return true;
        }
    }

    // 保存失败，返回false
    return false;
}

// ========== 私有辅助方法实现 ==========

/**
 * @brief 加载垃圾桶ID
 *
 * 从Preferences中加载垃圾桶ID：
 * 1. 打开Preferences命名空间（只读模式）
 * 2. 读取ID值，如果不存在则使用默认值-1
 * 3. 关闭Preferences命名空间
 *
 * 默认值-1表示垃圾桶ID未设置，需要在应用中设置有效的ID
 */
void ConfigManager::loadId() {
    // 打开Preferences命名空间（true表示只读模式）
    if (prefs.begin(NAMESPACE, true)) {
        // 从Flash读取ID，如果不存在则返回默认值-1
        data.id = prefs.getInt(KEY_ID, -1);

        // 关闭Preferences命名空间
        prefs.end();
    }
}

// ========== 持久化方法实现 ==========

/**
 * @brief 保存所有配置到Flash
 * @return true 保存成功，false 保存失败
 *
 * 保存所有需要持久化的配置到Flash中：
 * 1. 打开Preferences命名空间（读写模式）
 * 2. 逐个保存需要持久化的配置项
 * 3. 关闭Preferences命名空间
 *
 * 当前仅保存垃圾桶ID，可根据需要扩展保存其他配置
 */
bool ConfigManager::saveAll() {
    bool success = false;

    // 打开Preferences命名空间（false表示读写模式）
    if (prefs.begin(NAMESPACE, false)) {
        // 保存所有需要持久化的配置项

        // 保存垃圾桶ID
        success = prefs.putInt(KEY_ID, data.id);

        // 可以添加更多需要保存的配置项，例如：
        // prefs.putInt("key_name", value);
        // prefs.putString("key_name", "value");

        // 关闭Preferences命名空间
        prefs.end();
    }

    return success;
}

/**
 * @brief 从Flash加载所有配置
 * @return true 加载成功（ID有效），false 加载失败或ID无效
 *
 * 加载所有已保存的配置到内存中：
 * 1. 调用loadId()加载垃圾桶ID
 * 2. 可以加载其他配置项（当前未实现）
 * 3. 返回ID是否有效（不等于-1）
 *
 * 加载成功条件：ID != -1（表示ID已设置）
 */
bool ConfigManager::loadAll() {
    // 加载垃圾桶ID
    loadId();

    // 这里可以加载其他需要从Flash读取的配置
    // 例如：prefs.getInt("key_name", defaultValue);

    // 返回是否成功加载了有效配置
    // ID不等于-1表示配置有效
    return data.id != -1;
}

/**
 * @brief 重置为默认值
 *
 * 恢复出厂设置，包括：
 * 1. 重置内存中的所有配置数据为默认值
 * 2. 清除Flash中保存的所有配置
 *
 * 注意：此操作不可逆，会丢失所有已保存的配置
 */
void ConfigManager::resetToDefaults() {
    // 重置内存中的配置数据
    data.id = -1; // ID重置为未设置状态
    data.status = BinConfig::STATUS_NORMAL; // 状态重置为正常
    data.capacity = 0; // 容量重置为0%
    data.isOnline = false; // 在线状态重置为离线

    // 清除Flash中的配置
    // 打开Preferences命名空间（false表示读写模式）
    if (prefs.begin(NAMESPACE, false)) {
        // 清除命名空间下的所有键值对
        prefs.clear();

        // 关闭Preferences命名空间
        prefs.end();
    }
}
