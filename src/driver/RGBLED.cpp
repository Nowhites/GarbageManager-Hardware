#include "driver/RGBLED.h"
#include "config/PinConfig.h"

// ========== 静态成员变量初始化 ==========

/**
 * @brief 静态单例指针初始化
 *
 * 初始化为nullptr，表示尚未创建实例
 * 这是懒汉式单例模式的关键，实例在首次调用getInstance()时创建
 */
RGBLED *RGBLED::instance = nullptr;

// ========== 构造函数实现 ==========

/**
 * @brief 私有构造函数实现
 *
 * 初始化NeoPixel LED条，配置引脚、LED数量和通信参数
 * 调用begin()初始化硬件，设置默认亮度并关闭所有LED
 *
 * 参数说明：
 * - RGB_COUNT: LED数量（从PinConfig.h获取）
 * - RGB_PIN: 控制引脚（从PinConfig.h获取）
 * - NEO_GRB + NEO_KHZ800: 颜色顺序和通信频率
 *    - NEO_GRB: 颜色顺序为Green-Red-Blue
 *    - NEO_KHZ800: 800kHz通信频率（适用于大部分WS2812B）
 */
RGBLED::RGBLED()
    : strip(RGB_COUNT, RGB_PIN, NEO_GRB + NEO_KHZ800) // 初始化Adafruit_NeoPixel对象
{
    // 初始化NeoPixel库和硬件
    strip.begin();

    // 立即更新LED显示，初始状态为关闭所有LED
    strip.show();

    // 设置LED亮度（0-255）
    // 较低亮度可以减少功耗和热量
    strip.setBrightness(DEFAULT_BRIGHTNESS);
}

// ========== 单例访问接口实现 ==========

/**
 * @brief 获取单例实例
 * @return RGBLED* 单例对象的指针
 *
 * 实现懒汉式单例模式：
 * 1. 检查instance是否为nullptr
 * 2. 如果是nullptr，创建新的RGBLED实例
 * 3. 返回实例指针
 *
 * 注意：这不是线程安全的，但在ESP32单线程环境中足够使用
 */
RGBLED *RGBLED::getInstance() {
    // 检查是否已创建实例
    if (instance == nullptr) {
        // 首次调用，创建新实例
        instance = new RGBLED();
    }
    // 返回已存在的实例
    return instance;
}

// ========== 状态显示方法实现 ==========

/**
 * @brief 显示红色状态
 *
 * 设置第一个LED为红色（RGB: 255, 0, 0）
 * 调用show()方法更新LED显示
 *
 * 使用场景：
 * - 垃圾桶溢出报警
 * - 传感器数据异常
 * - 网络连接失败
 * - 系统错误状态
 */
void RGBLED::showRed() {
    // 设置LED颜色：红色 (R=255, G=0, B=0)
    // 参数：LED索引（0表示第一个LED），颜色值
    strip.setPixelColor(0, Adafruit_NeoPixel::Color(255, 0, 0));

    // 更新LED显示，将颜色发送到LED
    strip.show();
}

/**
 * @brief 显示绿色状态
 *
 * 设置第一个LED为绿色（RGB: 0, 255, 0）
 * 调用show()方法更新LED显示
 *
 * 使用场景：
 * - 系统正常运行
 * - 网络连接成功
 * - 数据上传完成
 * - 垃圾桶状态正常
 */
void RGBLED::showGreen() {
    // 设置LED颜色：绿色 (R=0, G=255, B=0)
    // 参数：LED索引（0表示第一个LED），颜色值
    strip.setPixelColor(0, Adafruit_NeoPixel::Color(0, 255, 0));

    // 更新LED显示，将颜色发送到LED
    strip.show();
}

/**
 * @brief 显示黄色状态
 *
 * 设置第一个LED为黄色（RGB: 255, 255, 0）
 * 红色和绿色混合得到黄色
 * 调用show()方法更新LED显示
 *
 * 使用场景：
 * - 系统启动中/初始化
 * - 正在连接网络
 * - 传感器正在校准
 * - 垃圾桶即将满的状态
 */
void RGBLED::showYellow() {
    // 设置LED颜色：黄色 (R=255, G=255, B=0)
    // 参数：LED索引（0表示第一个LED），颜色值
    strip.setPixelColor(0, Adafruit_NeoPixel::Color(255, 255, 0));

    // 更新LED显示，将颜色发送到LED
    strip.show();
}
