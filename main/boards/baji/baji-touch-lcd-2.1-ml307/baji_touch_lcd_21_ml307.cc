#include "application.h"
#include "assets/lang_config.h"
#include "codecs/es8311_audio_codec.h"
#include "codecs/no_audio_codec.h"
#include "config.h"
#include "display/lcd_display.h"
#include "dual_network_board.h"
#include "settings.h"
#include "system_reset.h"
#include "wifi_board.h"

#include <driver/i2c_master.h>
#include <driver/ledc.h>
#include <driver/rtc_io.h>
#include <iot_button.h>
#include <esp_lcd_panel_io.h>
#include <esp_lcd_panel_ops.h>
#include <esp_lcd_st77916.h>
#include <esp_log.h>
#include <esp_sleep.h>
#include <esp_timer.h>
#include "esp_io_expander_tca9554.h"

#define TAG "baji_lcd_2_1_ml307"

#define LCD_OPCODE_WRITE_CMD (0x02ULL)
#define LCD_OPCODE_READ_CMD (0x03ULL)
#define LCD_OPCODE_WRITE_COLOR (0x32ULL)
#include <driver/gpio.h>
#include <esp_lcd_touch_cst816s.h>
#include <esp_lcd_touch_cst9217.h>
#include <esp_lvgl_port.h>
#include <freertos/semphr.h>
#include <algorithm>
#include <atomic>
#include <cassert>
#include <functional>
#include <string>
#include <utility>

// ST77916 扩展初始化序列，依次发送命令、参数并执行所需延时。
static const st77916_lcd_init_cmd_t vendor_specific_init_new[] = {
    {0xfe, (uint8_t[]){0x00}, 0, 0},
    {0xef, (uint8_t[]){0x00}, 0, 0},
    {0x80, (uint8_t[]){0x19}, 1, 0},
    {0x82, (uint8_t[]){0x09}, 1, 0},
    {0x83, (uint8_t[]){0x03}, 1, 0},
    {0x88, (uint8_t[]){0x00}, 1, 0},
    {0x89, (uint8_t[]){0x38}, 1, 0},
    {0x8A, (uint8_t[]){0x40}, 1, 0},
    {0x8B, (uint8_t[]){0x0A}, 1, 0},
    {0x8C, (uint8_t[]){0x00}, 1, 0},
    {0x81, (uint8_t[]){0xFF}, 1, 0},
    {0x84, (uint8_t[]){0xFF}, 1, 0},
    {0x85, (uint8_t[]){0xFF}, 1, 0},
    {0x86, (uint8_t[]){0xFF}, 1, 0},
    {0x87, (uint8_t[]){0xFF}, 1, 0},
    {0x8E, (uint8_t[]){0xFF}, 1, 0},
    {0x8F, (uint8_t[]){0xFF}, 1, 0},
    {0x98, (uint8_t[]){0x3E}, 1, 0},
    {0x99, (uint8_t[]){0x3E}, 1, 0},
    {0x7D, (uint8_t[]){0x72}, 1, 0},
    {0x70, (uint8_t[]){0x02, 0x03, 0x03, 0x06, 0x03, 0x03, 0x09, 0x07, 0x09, 0x03}, 10, 0},
    {0x90, (uint8_t[]){0x06, 0x06, 0x01, 0x01}, 4, 0},
    {0x93, (uint8_t[]){0x02, 0xFF, 0x00}, 3, 0},
    {0xCB, (uint8_t[]){0x02}, 1, 0},
    {0xFB, (uint8_t[]){0x00, 0x00}, 2, 0},
    {0xF6, (uint8_t[]){0xC0}, 1, 0},
    {0x6C, (uint8_t[]){0x00, 0x00, 0x22, 0x00, 0xCC, 0x04, 0x58}, 7, 0},
    {0xAA, (uint8_t[]){0x0B, 0x00}, 2, 0},
    {0xEC, (uint8_t[]){0x07}, 1, 0},
    {0xF9, (uint8_t[]){0x40}, 1, 0},
    {0xEB, (uint8_t[]){0x01, 0x67}, 2, 0},
    {0x74, (uint8_t[]){0x01, 0x60, 0x00, 0x00, 0x00, 0x00}, 6, 0},
    {0xB5, (uint8_t[]){0x14, 0x14, 0x14}, 3, 0},
    {0x6E, (uint8_t[]){0x0B, 0x0B, 0x09, 0x09, 0x13, 0x13, 0x11, 0x11, 0x16, 0x15, 0x01,
                       0x04, 0x00, 0x0D, 0x1D, 0x00, 0x00, 0x1D, 0x0D, 0x00, 0x04, 0x08,
                       0x15, 0x16, 0x12, 0x12, 0x14, 0x14, 0x0A, 0x0A, 0x0C, 0x0C},
     32, 0},
    {0x60, (uint8_t[]){0x38, 0x1C, 0x13, 0x56}, 4, 0},
    {0x61, (uint8_t[]){0xF8, 0x0A, 0x13, 0x56}, 4, 0},
    {0x62, (uint8_t[]){0xF8, 0x0B, 0x13, 0x56}, 4, 0},
    {0x63, (uint8_t[]){0x38, 0x1C, 0x13, 0x56}, 4, 0},
    {0x64, (uint8_t[]){0x38, 0x20, 0x72, 0xF8, 0x13, 0x56}, 6, 0},
    {0x65, (uint8_t[]){0x78, 0x1A, 0x70, 0x0B, 0x56, 0x13}, 6, 0},
    {0x66, (uint8_t[]){0x38, 0x24, 0x72, 0xFC, 0x13, 0x56}, 6, 0},
    {0x68, (uint8_t[]){0xB3, 0x08, 0x0E, 0x08, 0x0E, 0x0A, 0x0A}, 7, 0},
    {0x69, (uint8_t[]){0xB3, 0x08, 0x0E, 0x08, 0x0E, 0x0A, 0x0A}, 7, 0},
    {0x6A, (uint8_t[]){0x00, 0x00}, 2, 0},
    {0x3A, (uint8_t[]){0x55}, 1, 0},
    {0x36, (uint8_t[]){0x00}, 1, 0},
    {0x7C, (uint8_t[]){0xB6, 0x29}, 2, 0},
    {0xAC, (uint8_t[]){0x40}, 1, 0},
    {0xC3, (uint8_t[]){0x1A}, 1, 0},
    {0xC4, (uint8_t[]){0x24}, 1, 0},
    {0xC9, (uint8_t[]){0x2F}, 1, 0},
    {0xF0, (uint8_t[]){0x11, 0x17, 0x08, 0x06, 0x05, 0x38}, 6, 0},
    {0xF1, (uint8_t[]){0x4D, 0x72, 0x72, 0x2D, 0x34, 0x8F}, 6, 0},
    {0xF2, (uint8_t[]){0x11, 0x17, 0x08, 0x06, 0x05, 0x38}, 6, 0},
    {0xF3, (uint8_t[]){0x4D, 0x72, 0x72, 0x2D, 0x34, 0x8F}, 6, 0},
    {0xB4, (uint8_t[]){0x0A}, 1, 0},
    {0x35, (uint8_t[]){0x00}, 1, 0},
    {0xFE, (uint8_t[]){0x00}, 0, 0},
    {0xEE, (uint8_t[]){0x00}, 0, 0},
    {0x11, (uint8_t[]){0x00}, 0, 20},
    {0x29, (uint8_t[]){0x00}, 0, 20},
};

// 双网络板卡：初始化本机外设，并保存网络切换偏好。
class CustomBoard : public DualNetworkBoard {
private:
    // 板载外设。
    i2c_master_bus_handle_t i2c_bus_ = nullptr;
    esp_io_expander_handle_t io_expander = nullptr;
    LcdDisplay* display_ = nullptr;

    // iot_button 负责按键消抖和点击/长按状态机；驱动只提供当前电平。
    struct ButtonDriver {
        button_driver_t base = {};
        CustomBoard* owner = nullptr;
        gpio_num_t gpio = GPIO_NUM_NC;
        uint32_t expander_mask = 0;
        bool armed = false;
        bool last_pressed = false;
    };
    ButtonDriver key_1_driver_;
    ButtonDriver key_2_driver_;
    ButtonDriver key_on_driver_;
    button_handle_t key_1_button_ = nullptr;
    button_handle_t key_2_button_ = nullptr;
    button_handle_t key_on_button_ = nullptr;
    std::atomic<bool> button_action_pending_{false};
    std::atomic<bool> shutdown_requested_{false};

    // 触摸输入与显示同步状态。
    esp_lcd_panel_io_handle_t touch_io_ = nullptr;
    esp_lcd_touch_handle_t touch_ = nullptr;
    lv_indev_t* touch_indev_ = nullptr;
    lv_display_t* lvgl_display_ = nullptr;
    SemaphoreHandle_t te_sem_ = nullptr;
    bool first_flush_ = true;        // 每轮分块刷新只等待一次同步信号。
    bool te_warning_shown_ = false;  // 同步信号异常时只提示一次。

    // 网络切换与延迟重启状态。
    esp_timer_handle_t switch_timer_ = nullptr;
    bool switch_pending_ = false;  // 防止重复请求触发多次切换。

    // 初始化电源保持输出，再启动其他外设。
    void InitializePower() {
        gpio_config_t config = {};
        config.pin_bit_mask = 1ULL << POWER_HOLD_GPIO;
        config.mode = GPIO_MODE_OUTPUT;
        ESP_ERROR_CHECK(gpio_set_level(POWER_HOLD_GPIO, 1));
        ESP_ERROR_CHECK(gpio_config(&config));
    }

    // 创建供触摸、音频编解码器和扩展 IO 共用的 I2C 总线。
    void InitializeI2c() {
        i2c_master_bus_config_t i2c_bus_cfg = {
            .i2c_port = (i2c_port_t)0,
            .sda_io_num = I2C_SDA_IO,
            .scl_io_num = I2C_SCL_IO,
            .clk_source = I2C_CLK_SRC_DEFAULT,
        };
        ESP_ERROR_CHECK(i2c_new_master_bus(&i2c_bus_cfg, &i2c_bus_));
    }

    // 先设置安全输出状态，再同步复位屏幕与触摸控制器。
    void InitializeTca9554(void) {
        esp_err_t ret = esp_io_expander_new_i2c_tca9554(i2c_bus_, I2C_ADDRESS, &io_expander);
        ESP_ERROR_CHECK(ret);

        const uint32_t output_mask = IO_EXPANDER_PIN_NUM_5 | IO_EXPANDER_PIN_NUM_7 |
                                     IO_EXPANDER_PIN_NUM_0 | IO_EXPANDER_PIN_NUM_1;
        // 先预置输出锁存器，再切换方向，避免产生意外控制脉冲。
        ESP_ERROR_CHECK(io_expander->write_output_reg(io_expander, 0));
        ret = esp_io_expander_set_dir(io_expander, output_mask, IO_EXPANDER_OUTPUT);
        ESP_ERROR_CHECK(ret);

        // 屏幕和触摸共用复位信号，复位期间保持功放关闭。
        ret = esp_io_expander_set_level(io_expander, IO_EXPANDER_PIN_NUM_7, 1);
        ESP_ERROR_CHECK(ret);
        vTaskDelay(pdMS_TO_TICKS(300));
        ret = esp_io_expander_set_level(io_expander, IO_EXPANDER_PIN_NUM_7, 0);
        ESP_ERROR_CHECK(ret);
        vTaskDelay(pdMS_TO_TICKS(300));
        ret = esp_io_expander_set_level(io_expander, IO_EXPANDER_PIN_NUM_7, 1);
        ESP_ERROR_CHECK(ret);
        vTaskDelay(pdMS_TO_TICKS(120));
    }

    // 初始化屏幕 QSPI 总线，传输容量覆盖分块刷新所需缓冲区。
    void InitializeSpi() {
        ESP_LOGI(TAG, "初始化屏幕 QSPI 总线");

        const spi_bus_config_t bus_config = TAIJIPI_ST77916_PANEL_BUS_QSPI_CONFIG(
            QSPI_PIN_NUM_LCD_PCLK, QSPI_PIN_NUM_LCD_DATA0, QSPI_PIN_NUM_LCD_DATA1,
            QSPI_PIN_NUM_LCD_DATA2, QSPI_PIN_NUM_LCD_DATA3, QSPI_LCD_H_RES * 80 * sizeof(uint16_t));
        ESP_ERROR_CHECK(spi_bus_initialize(QSPI_LCD_HOST, &bus_config, SPI_DMA_CH_AUTO));
    }

    // 读取屏幕标识，使用专用初始化序列并创建显示设备。
    void Initializest77916Display() {
        esp_lcd_panel_io_handle_t panel_io = nullptr;
        esp_lcd_panel_handle_t panel = nullptr;

        ESP_LOGI(TAG, "创建屏幕通信接口");

        esp_lcd_panel_io_spi_config_t io_config = {
            .cs_gpio_num = QSPI_PIN_NUM_LCD_CS,
            .dc_gpio_num = GPIO_NUM_NC,
            .spi_mode = 0,
            .pclk_hz = 3 * 1000 * 1000,
            .trans_queue_depth = 10,
            .on_color_trans_done = NULL,
            .user_ctx = NULL,
            .lcd_cmd_bits = 32,
            .lcd_param_bits = 8,
            .flags =
                {
                    .dc_low_on_data = 0,
                    .octal_mode = 0,
                    .quad_mode = 1,
                    .sio_mode = 0,
                    .lsb_first = 0,
                    .cs_high_active = 0,
                },
        };
        ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)QSPI_LCD_HOST,
                                                 &io_config, &panel_io));

        ESP_LOGI(TAG, "安装 ST77916 屏幕驱动");

        st77916_vendor_config_t vendor_config = {
            .flags =
                {
                    .use_qspi_interface = 1,
                },
        };

        printf("-------------------------------------- 选择屏幕初始化序列 -------------------------------------- \r\n");
        esp_err_t ret;
        int lcd_cmd = 0x04;
        uint8_t register_data[3] = {};  // 读取结果仅用于诊断。
        size_t param_size = sizeof(register_data);
        lcd_cmd &= 0xff;
        lcd_cmd <<= 8;
        lcd_cmd |= LCD_OPCODE_READ_CMD << 24;
        ret = esp_lcd_panel_io_rx_param(panel_io, lcd_cmd, register_data, param_size);
        if (ret == ESP_OK) {
            printf("寄存器 0x04 数据: %02x %02x %02x\n", register_data[0], register_data[1],
                   register_data[2]);
        } else {
            printf("读取寄存器 0x04 失败，错误码: %d\n", ret);
        }

        // 切换传输频率前释放低速接口，随后使用高速像素传输。
        ESP_ERROR_CHECK(esp_lcd_panel_io_del(panel_io));
        io_config.pclk_hz = 40 * 1000 * 1000;
        if (esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)QSPI_LCD_HOST, &io_config,
                                     &panel_io) != ESP_OK) {
            printf("设置屏幕 SPI 通信参数失败\r\n");
            return;
        }
        printf("屏幕 SPI 通信参数设置成功\r\n");

        // 固定使用本板面板参数，避免标识读回异常时误用默认序列。
        vendor_config.init_cmds = vendor_specific_init_new;
        vendor_config.init_cmds_size =
            sizeof(vendor_specific_init_new) / sizeof(st77916_lcd_init_cmd_t);
        printf("使用扩展屏幕初始化序列。\n");
        printf("------------------------------------- 屏幕初始化序列选择完成 ------------------------------------- \r\n");

        esp_lcd_panel_dev_config_t panel_config = {};
        panel_config.rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB;
        panel_config.bits_per_pixel = QSPI_LCD_BIT_PER_PIXEL;
        panel_config.reset_gpio_num = QSPI_PIN_NUM_LCD_RST;
        panel_config.vendor_config = &vendor_config;
        ESP_ERROR_CHECK(esp_lcd_new_panel_st77916(panel_io, &panel_config, &panel));

        esp_lcd_panel_reset(panel);
        esp_lcd_panel_init(panel);
        esp_lcd_panel_disp_on_off(panel, true);
        esp_lcd_panel_swap_xy(panel, DISPLAY_SWAP_XY);
        esp_lcd_panel_mirror(panel, DISPLAY_MIRROR_X, DISPLAY_MIRROR_Y);

        // 使屏幕在垂直消隐时输出同步信号。
        const uint8_t te_mode = 0;
        ESP_ERROR_CHECK(esp_lcd_panel_io_tx_param(
            panel_io, (LCD_OPCODE_WRITE_CMD << 24) | (0x35 << 8), &te_mode, 1));

        display_ = new SpiLcdDisplay(panel_io, panel, DISPLAY_WIDTH, DISPLAY_HEIGHT,
                                     DISPLAY_OFFSET_X, DISPLAY_OFFSET_Y, DISPLAY_MIRROR_X,
                                     DISPLAY_MIRROR_Y, DISPLAY_SWAP_XY);
        lvgl_display_ = lv_display_get_default();
        assert(lvgl_display_ != nullptr);
    }

    // 识别兼容的触摸控制器；设备缺失时保留显示能力。
    void InitializeTouch() {
        esp_lcd_panel_io_i2c_config_t io_config = {};
        using CreateTouch = esp_err_t (*)(esp_lcd_panel_io_handle_t, const esp_lcd_touch_config_t*,
                                          esp_lcd_touch_handle_t*);
        CreateTouch create_touch = nullptr;
        if (i2c_master_probe(i2c_bus_, ESP_LCD_TOUCH_IO_I2C_CST816S_ADDRESS, 100) == ESP_OK) {
            io_config.dev_addr = ESP_LCD_TOUCH_IO_I2C_CST816S_ADDRESS;
            create_touch = esp_lcd_touch_new_i2c_cst816s;
        } else if (i2c_master_probe(i2c_bus_, ESP_LCD_TOUCH_IO_I2C_CST9217_ADDRESS, 100) ==
                   ESP_OK) {
            io_config.dev_addr = ESP_LCD_TOUCH_IO_I2C_CST9217_ADDRESS;
            create_touch = esp_lcd_touch_new_i2c_cst9217;
        } else {
            ESP_LOGW(TAG, "未检测到兼容的触摸控制器");
            return;
        }
        io_config.scl_speed_hz = 100000;
        io_config.control_phase_bytes = 1;
        io_config.lcd_cmd_bits = 8;
        io_config.flags.disable_control_phase = true;
        esp_err_t ret = esp_lcd_new_panel_io_i2c(i2c_bus_, &io_config, &touch_io_);
        if (ret != ESP_OK) {
            ESP_LOGW(TAG, "创建触摸接口失败: %s", esp_err_to_name(ret));
            return;
        }
        esp_lcd_touch_config_t touch_config = {};
        touch_config.x_max = DISPLAY_WIDTH;
        touch_config.y_max = DISPLAY_HEIGHT;
        touch_config.rst_gpio_num = TP_PIN_NUM_RST;
        touch_config.int_gpio_num = TP_PIN_NUM_INT;

        // 触摸坐标与屏幕显示方向保持一致。
        touch_config.flags.swap_xy = DISPLAY_SWAP_XY;
        touch_config.flags.mirror_x = DISPLAY_MIRROR_X;
        touch_config.flags.mirror_y = DISPLAY_MIRROR_Y;
        ret = create_touch(touch_io_, &touch_config, &touch_);
        if (ret != ESP_OK) {
            ESP_LOGW(TAG, "初始化触摸失败: %s", esp_err_to_name(ret));
            esp_lcd_panel_io_del(touch_io_);
            touch_io_ = nullptr;
            return;
        }
        lvgl_port_touch_cfg_t config = {};
        config.disp = lvgl_display_;
        config.handle = touch_;
        DisplayLockGuard lock(display_);
        touch_indev_ = lvgl_port_add_touch(&config);
        assert(touch_indev_ != nullptr);
    }

    // 注册同步中断和刷新事件，将有界等待放在显示任务中。
    void InitializeTeSync() {
        te_sem_ = xSemaphoreCreateBinary();
        assert(te_sem_ != nullptr);
        gpio_config_t config = {};
        config.pin_bit_mask = 1ULL << QSPI_PIN_NUM_LCD_TE;
        config.mode = GPIO_MODE_INPUT;
        config.intr_type = GPIO_INTR_POSEDGE;
        config.pull_down_en = GPIO_PULLDOWN_ENABLE;
        ESP_ERROR_CHECK(gpio_config(&config));
        esp_err_t ret = gpio_install_isr_service(0);
        if (ret != ESP_ERR_INVALID_STATE) {
            ESP_ERROR_CHECK(ret);
        }
        ESP_ERROR_CHECK(gpio_isr_handler_add(QSPI_PIN_NUM_LCD_TE, OnTeSync, this));
        DisplayLockGuard lock(display_);
        lv_display_add_event_cb(lvgl_display_, OnDisplayFlush, LV_EVENT_FLUSH_START, this);
        lv_display_add_event_cb(lvgl_display_, OnDisplayFlush, LV_EVENT_FLUSH_FINISH, this);
    }

    // 中断仅发送同步通知，像素传输由显示任务完成。
    static void IRAM_ATTR OnTeSync(void* arg) {
        auto board = static_cast<CustomBoard*>(arg);
        BaseType_t wake = pdFALSE;
        xSemaphoreGiveFromISR(board->te_sem_, &wake);
        if (wake == pdTRUE) {
            portYIELD_FROM_ISR();
        }
    }

    // 第一块传输前等待新脉冲，最后一块传输后重置本轮刷新标记。
    static void OnDisplayFlush(lv_event_t* event) {
        auto board = static_cast<CustomBoard*>(lv_event_get_user_data(event));
        if (lv_event_get_code(event) == LV_EVENT_FLUSH_START && board->first_flush_) {
            board->first_flush_ = false;
            // 丢弃上轮遗留的信号，等待下一次同步脉冲。
            xSemaphoreTake(board->te_sem_, 0);
            if (xSemaphoreTake(board->te_sem_, pdMS_TO_TICKS(25)) != pdTRUE &&
                !board->te_warning_shown_) {
                ESP_LOGW(TAG, "未收到屏幕同步信号，使用有界超时继续刷新");
                board->te_warning_shown_ = true;
            }
        } else if (lv_event_get_code(event) == LV_EVENT_FLUSH_FINISH &&
                   lv_display_flush_is_last(board->lvgl_display_)) {
            board->first_flush_ = true;
        }
    }

    // 配网操作仅在 Wi-Fi 模式生效，不改变已保存的网络选择。
    void RequestWifiConfig() {
        ScheduleButtonAction([this]() {
            if (switch_pending_) {
                return;
            }
            if (GetNetworkType() != NetworkType::WIFI) {
                display_->ShowNotification("请先切换到 Wi-Fi 网络");
                return;
            }
            const auto state = Application::GetInstance().GetDeviceState();
            if (state != kDeviceStateWifiConfiguring && state != kDeviceStateAudioTesting) {
                auto& wifi_board = static_cast<WifiBoard&>(GetCurrentBoard());
                wifi_board.EnterWifiConfigMode();
            }
        });
    }

    // 建立延迟重启计时器，通知展示期间让主任务继续运行。
    void InitializeNetworkSwitch() {
        esp_timer_create_args_t config = {};
        config.callback = [](void*) {
            Application::GetInstance().Schedule([]() { Application::GetInstance().Reboot(); });
        };
        config.name = "baji_net_switch";
        ESP_ERROR_CHECK(esp_timer_create(&config, &switch_timer_));
    }

    // 将切换交给主任务，统一保存偏好、更新通知并安排重启。
    void RequestNetworkSwitch() {
        ScheduleButtonAction([this]() {
            const auto state = Application::GetInstance().GetDeviceState();
            if (switch_pending_ ||
                (state != kDeviceStateStarting && state != kDeviceStateWifiConfiguring)) {
                return;
            }
            switch_pending_ = true;

            // 保存网络选择，重启后由网络基类读取。
            const bool to_wifi = GetNetworkType() == NetworkType::ML307;
            Settings settings("network", true);
            settings.SetInt("type", to_wifi ? 0 : 1);

            display_->ShowNotification(to_wifi ? Lang::Strings::SWITCH_TO_WIFI_NETWORK
                                               : Lang::Strings::SWITCH_TO_4G_NETWORK);
            // 为切换通知预留展示时间，再触发重启。
            ESP_ERROR_CHECK(esp_timer_start_once(switch_timer_, 1000000));
        });
    }

    // 保持复位信号无效，输出开机脉冲后释放控制线。
    void InitializeModem() {
        ESP_ERROR_CHECK(esp_io_expander_set_level(io_expander, IO_EXPANDER_PIN_NUM_0, 0));
        ESP_ERROR_CHECK(esp_io_expander_set_level(io_expander, IO_EXPANDER_PIN_NUM_1, 1));
        vTaskDelay(pdMS_TO_TICKS(1500));
        ESP_ERROR_CHECK(esp_io_expander_set_level(io_expander, IO_EXPANDER_PIN_NUM_1, 0));
    }

    // 最多保留一个待处理的普通按键操作，避免主任务繁忙时积压。
    void ScheduleButtonAction(std::function<void()> action) {
        if (shutdown_requested_.load() || button_action_pending_.exchange(true)) {
            return;
        }
        Application::GetInstance().Schedule([this, action = std::move(action)]() {
            button_action_pending_.store(false);
            if (!shutdown_requested_.load()) {
                action();
            }
        });
    }

    // 音量按十个百分点调整，并通过编解码器保存设置。
    void ChangeVolume(int delta) {
        ScheduleButtonAction([this, delta]() {
            auto codec = GetAudioCodec();
            const int volume = std::clamp(codec->output_volume() + delta, 0, 100);
            codec->SetOutputVolume(volume);
            display_->ShowNotification("音量：" + std::to_string(volume) + "%");
        });
    }

    static uint8_t GetButtonLevel(button_driver_t* raw_driver) {
        auto* driver = reinterpret_cast<ButtonDriver*>(raw_driver);
        bool pressed = false;
        if (driver->gpio != GPIO_NUM_NC) {
            pressed = gpio_get_level(driver->gpio) == 0;
        } else {
            uint32_t levels = 0;
            if (esp_io_expander_get_level(driver->owner->io_expander, driver->expander_mask, &levels) != ESP_OK) {
                return driver->last_pressed ? 1 : 0;
            }
            pressed = (levels & driver->expander_mask) == 0;
        }
        driver->last_pressed = pressed;

        // 忽略启动时已经按下的键，必须先松开再进入正常检测。
        if (!driver->armed) {
            if (!pressed) {
                driver->armed = true;
            }
            return 0;
        }
        return pressed ? 1 : 0;
    }

    void ConfigureButtonDriver(ButtonDriver& driver, gpio_num_t gpio, uint32_t expander_mask) {
        driver.owner = this;
        driver.gpio = gpio;
        driver.expander_mask = expander_mask;
        driver.base.enable_power_save = false;
        driver.base.get_key_level = GetButtonLevel;
    }

    void CompletePowerOff() {
        if (shutdown_requested_.load()) {
            Application::GetInstance().Schedule([this]() { PowerOff(); });
        }
    }

    // 长按开始时提示，长按释放时执行断电。
    void RequestPowerOff() {
        if (shutdown_requested_.exchange(true)) {
            return;
        }
        Application::GetInstance().Schedule([this]() {
            display_->ShowNotification("松开按键关机");
        });
    }

    // 关闭功放和背光，再释放电源保持；外部供电时进入深度睡眠。
    void PowerOff() {
        ESP_LOGI(TAG, "关闭设备，按电源键可重新开机");
        ESP_ERROR_CHECK(esp_sleep_enable_ext0_wakeup(KEY_ON_BUTTON_GPIO, 0));
        ESP_ERROR_CHECK_WITHOUT_ABORT(
            esp_io_expander_set_level(io_expander, IO_EXPANDER_PIN_NUM_5, 0));
        ESP_ERROR_CHECK(gpio_reset_pin(DISPLAY_BACKLIGHT_PIN));
        ESP_ERROR_CHECK(gpio_set_direction(DISPLAY_BACKLIGHT_PIN, GPIO_MODE_OUTPUT));
        ESP_ERROR_CHECK(gpio_set_level(DISPLAY_BACKLIGHT_PIN, 0));
        ESP_ERROR_CHECK(gpio_set_level(POWER_HOLD_GPIO, 0));
        esp_deep_sleep_start();
    }

    // 电源按键直接读取 GPIO；扩展按键由 TCA9554 读取。
    void InitializeButtons() {
        ESP_ERROR_CHECK(rtc_gpio_deinit(KEY_ON_BUTTON_GPIO));
        gpio_config_t button_config = {};
        button_config.pin_bit_mask = 1ULL << KEY_ON_BUTTON_GPIO;
        button_config.mode = GPIO_MODE_INPUT;
        button_config.pull_up_en = GPIO_PULLUP_ENABLE;
        ESP_ERROR_CHECK(gpio_config(&button_config));
        ESP_ERROR_CHECK(esp_io_expander_set_dir(
            io_expander, KEY_1_EXPANDER_PIN | KEY_2_EXPANDER_PIN, IO_EXPANDER_INPUT));

        ConfigureButtonDriver(key_1_driver_, GPIO_NUM_NC, KEY_1_EXPANDER_PIN);
        ConfigureButtonDriver(key_2_driver_, GPIO_NUM_NC, KEY_2_EXPANDER_PIN);
        ConfigureButtonDriver(key_on_driver_, KEY_ON_BUTTON_GPIO, 0);

        const button_config_t key_1_config = {.long_press_time = 60000, .short_press_time = 300};
        const button_config_t key_2_config = {.long_press_time = 2000, .short_press_time = 300};
        const button_config_t key_on_config = {.long_press_time = 3000, .short_press_time = 300};
        ESP_ERROR_CHECK(iot_button_create(&key_1_config, &key_1_driver_.base, &key_1_button_));
        ESP_ERROR_CHECK(iot_button_create(&key_2_config, &key_2_driver_.base, &key_2_button_));
        ESP_ERROR_CHECK(iot_button_create(&key_on_config, &key_on_driver_.base, &key_on_button_));

        iot_button_register_cb(key_1_button_, BUTTON_SINGLE_CLICK, nullptr,
                               [](void*, void* user_data) {
                                   static_cast<CustomBoard*>(user_data)->ChangeVolume(-10);
                               }, this);
        iot_button_register_cb(key_1_button_, BUTTON_DOUBLE_CLICK, nullptr,
                               [](void*, void* user_data) {
                                   static_cast<CustomBoard*>(user_data)->RequestNetworkSwitch();
                               }, this);
        iot_button_register_cb(key_2_button_, BUTTON_SINGLE_CLICK, nullptr,
                               [](void*, void* user_data) {
                                   static_cast<CustomBoard*>(user_data)->ChangeVolume(10);
                               }, this);
        iot_button_register_cb(key_2_button_, BUTTON_LONG_PRESS_START, nullptr,
                               [](void*, void* user_data) {
                                   static_cast<CustomBoard*>(user_data)->RequestWifiConfig();
                               }, this);
        iot_button_register_cb(key_on_button_, BUTTON_SINGLE_CLICK, nullptr,
                               [](void*, void* user_data) {
                                   auto* board = static_cast<CustomBoard*>(user_data);
                                   board->ScheduleButtonAction([]() {
                                       Application::GetInstance().ToggleChatState();
                                   });
                               }, this);
        iot_button_register_cb(key_on_button_, BUTTON_LONG_PRESS_START, nullptr,
                               [](void*, void* user_data) {
                                   static_cast<CustomBoard*>(user_data)->RequestPowerOff();
                               }, this);
        iot_button_register_cb(key_on_button_, BUTTON_LONG_PRESS_UP, nullptr,
                               [](void*, void* user_data) {
                                   static_cast<CustomBoard*>(user_data)->CompletePowerOff();
                               }, this);
    }

public:
    // 首次默认 Wi-Fi，后续恢复已保存的网络类型。
    CustomBoard() : DualNetworkBoard(ML307_TX_PIN, ML307_RX_PIN, ML307_DTR_PIN, 0) {
        InitializePower();
        InitializeI2c();
        InitializeTca9554();

        InitializeSpi();
        Initializest77916Display();
        InitializeTouch();
        InitializeTeSync();

        InitializeNetworkSwitch();
        if (GetNetworkType() == NetworkType::ML307) {
            InitializeModem();
        }

        InitializeButtons();
        GetBacklight()->RestoreBrightness();
    }

    // 编解码器按需创建，随后通过扩展 IO 开启扬声器功放。
    virtual AudioCodec* GetAudioCodec() override {
        static Es8311AudioCodec audio_codec(
            i2c_bus_, TP_PORT, AUDIO_INPUT_SAMPLE_RATE, AUDIO_OUTPUT_SAMPLE_RATE,
            AUDIO_I2S_GPIO_MCLK, AUDIO_I2S_GPIO_BCLK, AUDIO_I2S_GPIO_WS, AUDIO_I2S_GPIO_DOUT,
            AUDIO_I2S_GPIO_DIN, AUDIO_CODEC_PA_PIN, AUDIO_CODEC_ES8311_ADDR);
        ESP_ERROR_CHECK(esp_io_expander_set_level(io_expander, IO_EXPANDER_PIN_NUM_5, 1));
        return &audio_codec;
    }

    virtual Display* GetDisplay() override { return display_; }

    virtual Backlight* GetBacklight() override {
        static PwmBacklight backlight(DISPLAY_BACKLIGHT_PIN, DISPLAY_BACKLIGHT_OUTPUT_INVERT);
        return &backlight;
    }
};

DECLARE_BOARD(CustomBoard);
