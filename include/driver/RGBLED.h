#ifndef RGBLED_H
#define RGBLED_H

#include <Adafruit_NeoPixel.h>

/**
 * @brief RGB LED驱动类（单例模式）
 *
 * 基于WS2812/NeoPixel LED的控制类，用于显示设备状态：
 * - 红灯：异常/错误状态
 * - 绿灯：正常运行状态
 * - 黄灯：警告/待机状态
 *
 * 采用单例设计模式，确保系统中只有一个RGB LED实例
 * 使用Adafruit_NeoPixel库进行LED控制
 */
class RGBLED {
private:
    Adafruit_NeoPixel strip; // NeoPixel LED条控制对象

    // 静态单例指针 - 存储唯一实例的指针
    static RGBLED *instance;

    /**
     * @brief 私有构造函数
     *
     * 防止外部直接实例化，确保只能通过getInstance()获取实例
     * 初始化NeoPixel LED条的基本参数
     */
    RGBLED();

public:
    // ========== 禁用复制和赋值 ==========

    /**
     * @brief 删除拷贝构造函数
     * 防止通过拷贝创建新实例，确保单例唯一性
     */
    RGBLED(const RGBLED &) = delete;

    /**
     * @brief 删除赋值运算符
     * 防止通过赋值创建新实例，确保单例唯一性
     */
    RGBLED &operator=(const RGBLED &) = delete;

    // ========== 单例访问接口 ==========

    /**
     * @brief 获取单例实例的静态方法
     * @return RGBLED* 单例对象的指针
     *
     * 实现懒汉式单例模式：
     * 1. 首次调用时创建实例
     * 2. 后续调用返回已存在的实例
     */
    static RGBLED *getInstance();

    // ========== 状态显示方法 ==========

    /**
     * @brief 显示红色状态
     *
     * 通常用于表示：
     * - 系统错误
     * - 网络连接失败
     * - 传感器故障
     * - 垃圾桶溢出警告
     */
    void showRed();

    /**
     * @brief 显示绿色状态
     *
     * 通常用于表示：
     * - 系统正常运行
     * - 网络连接正常
     * - 任务执行成功
     */
    void showGreen();

    /**
     * @brief 显示黄色状态
     *
     * 通常用于表示：
     * - 系统待机/低功耗模式
     * - 网络正在连接
     * - 传感器正在校准
     * - 警告状态（非紧急）
     */
    void showYellow();
};

#endif // RGBLED_H
