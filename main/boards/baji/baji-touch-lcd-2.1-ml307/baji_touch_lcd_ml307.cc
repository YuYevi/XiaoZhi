#include "dual_network_board.h"

#include "codecs/es8311_audio_codec.h"
#include "display/lcd_display.h"
#include "system_reset.h"

#include "application.h"
#include "assets/lang_config.h"
#include "button.h"
#include "config.h"
#include "../common/power_manager.h"

#include <esp_log.h>
#include "i2c_device.h"

#include <driver/i2c_master.h>
#include <driver/ledc.h>
#include <esp_lcd_panel_io.h>
#include <esp_lcd_panel_ops.h>
#include <esp_lcd_st77916.h>
#include <esp_timer.h>
#include "esp_io_expander_tca9554.h"

#include <algorithm>
#include <cstdlib>

#define TAG "baji_touch_lcd_2_1_ml307"

extern "C" void board_boot_power_on_gate(void) {
    BajiPower::BootPowerOnGate(PWR_BUTTON_GPIO, PWR_Control_PIN);
}

// Baji 2.1-inch QSPI panel, 360 x 360, RGB565.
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

class BajiAudioCodec : public Es8311AudioCodec {
private:
    esp_io_expander_handle_t io_expander_;

public:
    BajiAudioCodec(i2c_master_bus_handle_t bus, esp_io_expander_handle_t expander)
        : Es8311AudioCodec(bus, I2C_PORT, AUDIO_INPUT_SAMPLE_RATE, AUDIO_OUTPUT_SAMPLE_RATE,
                           AUDIO_I2S_GPIO_MCLK, AUDIO_I2S_GPIO_BCLK, AUDIO_I2S_GPIO_WS,
                           AUDIO_I2S_GPIO_DOUT, AUDIO_I2S_GPIO_DIN, GPIO_NUM_NC,
                           AUDIO_CODEC_ES8311_ADDR),
          io_expander_(expander) {}

    void EnableOutput(bool enable) override {
        if (!enable) {
            ESP_ERROR_CHECK_WITHOUT_ABORT(esp_io_expander_set_level(io_expander_, PA_SD_EXIO, 0));
        }
        Es8311AudioCodec::EnableOutput(enable);
        if (enable) {
            ESP_ERROR_CHECK_WITHOUT_ABORT(esp_io_expander_set_level(io_expander_, PA_SD_EXIO, 1));
        }
    }
};

class CustomBoard : public DualNetworkBoard {
private:
    i2c_master_bus_handle_t i2c_bus_;
    esp_io_expander_handle_t io_expander = NULL;
    LcdDisplay* display_;
    button_handle_t boot_btn, pwr_btn;
    button_driver_t* boot_btn_driver_ = nullptr;
    button_driver_t* pwr_btn_driver_ = nullptr;
    button_handle_t vol_up_btn, vol_down_btn;
    button_driver_t vol_up_btn_driver_ = {};
    button_driver_t vol_down_btn_driver_ = {};
    uint32_t key_levels_ = KEY_1_EXIO | KEY_2_EXIO;
    static CustomBoard* instance_;
    bool pending_network_switch_ = false;
    esp_timer_handle_t network_switch_timer_ = nullptr;

    static void NetworkSwitchConfirmTimeout(void* arg) {
        static_cast<CustomBoard*>(arg)->pending_network_switch_ = false;
    }

    void Shutdown() {
        BajiPower::Shutdown(PWR_BUTTON_GPIO, PWR_Control_PIN, [this]() {
            display_->ShowNotification("正在关机...", 2000);
            vTaskDelay(pdMS_TO_TICKS(500));

            // 断电前先停止排队播放，并关闭编解码器与功放。
            GetAudioCodec()->EnableOutput(false);
            Application::GetInstance().GetAudioService().Stop();
            vTaskDelay(pdMS_TO_TICKS(50));
            GetBacklight()->SetBrightness(0);
        });
    }

    void InitializeI2c() {
        // Initialize I2C peripheral
        i2c_master_bus_config_t i2c_bus_cfg = {
            .i2c_port = I2C_PORT,
            .sda_io_num = I2C_SDA_IO,
            .scl_io_num = I2C_SCL_IO,
            .clk_source = I2C_CLK_SRC_DEFAULT,
            .glitch_ignore_cnt = 7,
        };
        ESP_ERROR_CHECK(i2c_new_master_bus(&i2c_bus_cfg, &i2c_bus_));
    }

    void InitializeTca9554(void) {
        esp_err_t ret = esp_io_expander_new_i2c_tca9554(i2c_bus_, I2C_ADDRESS, &io_expander);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "TCA9554 create returned error");
            ESP_ERROR_CHECK(ret);
        }

        // P2、P3 接音量键，P5、P6、P7 分别控制功放、运行灯和屏幕复位。
        ret = esp_io_expander_set_dir(io_expander, KEY_1_EXIO | KEY_2_EXIO, IO_EXPANDER_INPUT);
        ESP_ERROR_CHECK(ret);
        ret = esp_io_expander_set_dir(io_expander, PA_SD_EXIO | RUN_LED_EXIO | LCD_RST_EXIO,
                                      IO_EXPANDER_OUTPUT);
        ESP_ERROR_CHECK(ret);
        ret = esp_io_expander_set_level(io_expander, PA_SD_EXIO | LCD_RST_EXIO, 0);
        ESP_ERROR_CHECK(ret);
        ret = esp_io_expander_set_level(io_expander, RUN_LED_EXIO, 1);
        ESP_ERROR_CHECK(ret);

        ESP_ERROR_CHECK(gpio_reset_pin(EX_INT_GPIO));
        ESP_ERROR_CHECK(gpio_set_direction(EX_INT_GPIO, GPIO_MODE_INPUT));
        ESP_ERROR_CHECK(gpio_set_pull_mode(EX_INT_GPIO, GPIO_PULLUP_ONLY));
        ret = esp_io_expander_get_level(io_expander, KEY_1_EXIO | KEY_2_EXIO, &key_levels_);
        ESP_ERROR_CHECK(ret);

        vTaskDelay(pdMS_TO_TICKS(20));
        ret = esp_io_expander_set_level(io_expander, LCD_RST_EXIO, 1);
        ESP_ERROR_CHECK(ret);
        vTaskDelay(pdMS_TO_TICKS(120));
    }

    void InitializeSpi() {
        ESP_LOGI(TAG, "Initialize QSPI bus");

        // clang-format off
        const spi_bus_config_t bus_config = TAIJIPI_ST77916_PANEL_BUS_QSPI_CONFIG(
            QSPI_PIN_NUM_LCD_PCLK,
            QSPI_PIN_NUM_LCD_DATA0,
            QSPI_PIN_NUM_LCD_DATA1,
            QSPI_PIN_NUM_LCD_DATA2,
            QSPI_PIN_NUM_LCD_DATA3,
            QSPI_LCD_H_RES * 80 * sizeof(uint16_t));
        // clang-format on
        ESP_ERROR_CHECK(spi_bus_initialize(QSPI_LCD_HOST, &bus_config, SPI_DMA_CH_AUTO));
    }

    void Initializest77916Display() {
        esp_lcd_panel_io_handle_t panel_io = nullptr;
        esp_lcd_panel_handle_t panel = nullptr;

        ESP_LOGI(TAG, "Install panel IO");

        esp_lcd_panel_io_spi_config_t io_config = {
            .cs_gpio_num = QSPI_PIN_NUM_LCD_CS,
            .dc_gpio_num = GPIO_NUM_NC,
            .spi_mode = 0,
            .pclk_hz = 40 * 1000 * 1000,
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

        ESP_LOGI(TAG, "Install ST77916 panel driver");

        st77916_vendor_config_t vendor_config = {
            .flags =
                {
                    .use_qspi_interface = 1,
                },
        };

        vendor_config.init_cmds = vendor_specific_init_new;
        vendor_config.init_cmds_size =
            sizeof(vendor_specific_init_new) / sizeof(st77916_lcd_init_cmd_t);

        esp_lcd_panel_dev_config_t panel_config = {};
        panel_config.rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB;
        panel_config.bits_per_pixel = QSPI_LCD_BIT_PER_PIXEL;
        panel_config.reset_gpio_num = QSPI_PIN_NUM_LCD_RST;
        panel_config.vendor_config = &vendor_config;
        ESP_ERROR_CHECK(esp_lcd_new_panel_st77916(panel_io, &panel_config, &panel));

        ESP_ERROR_CHECK(esp_lcd_panel_reset(panel));
        ESP_ERROR_CHECK(esp_lcd_panel_init(panel));
        ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel, true));
        ESP_ERROR_CHECK(esp_lcd_panel_swap_xy(panel, DISPLAY_SWAP_XY));
        ESP_ERROR_CHECK(esp_lcd_panel_mirror(panel, DISPLAY_MIRROR_X, DISPLAY_MIRROR_Y));

        display_ = new SpiLcdDisplay(panel_io, panel, DISPLAY_WIDTH, DISPLAY_HEIGHT,
                                     DISPLAY_OFFSET_X, DISPLAY_OFFSET_Y, DISPLAY_MIRROR_X,
                                     DISPLAY_MIRROR_Y, DISPLAY_SWAP_XY);
    }

    void InitializeButtonsCustom() {
        ESP_ERROR_CHECK(gpio_reset_pin(BOOT_BUTTON_GPIO));
        ESP_ERROR_CHECK(gpio_set_direction(BOOT_BUTTON_GPIO, GPIO_MODE_INPUT));
        ESP_ERROR_CHECK(gpio_reset_pin(PWR_BUTTON_GPIO));
        ESP_ERROR_CHECK(gpio_set_direction(PWR_BUTTON_GPIO, GPIO_MODE_INPUT));
        ESP_ERROR_CHECK(gpio_set_pull_mode(PWR_BUTTON_GPIO, GPIO_PULLUP_ONLY));
    }

    uint8_t GetKeyLevel(uint32_t pin) {
        // 读取输入寄存器会清除 INT，两个按键需共用同一次采样。
        if (!gpio_get_level(EX_INT_GPIO)) {
            uint32_t levels;
            if (esp_io_expander_get_level(io_expander, KEY_1_EXIO | KEY_2_EXIO, &levels) ==
                ESP_OK) {
                key_levels_ = levels;
            }
        }
        return (key_levels_ & pin) == 0;
    }

    void ShowVolumeOnDisplay(int volume) {
        display_->ShowNotification(Lang::Strings::VOLUME + std::to_string(volume));
    }

    void ChangeVolume(int delta) {
        Application::GetInstance().Schedule([this, delta]() {
            auto* codec = GetAudioCodec();
            int volume = std::clamp(codec->output_volume() + delta, 0, 100);
            codec->SetOutputVolume(volume);
            ShowVolumeOnDisplay(volume);
        });
    }

    void Mute() {
        Application::GetInstance().Schedule([this]() {
            GetAudioCodec()->SetOutputVolume(0);
            display_->ShowNotification(Lang::Strings::MUTED);
        });
    }

    void RequestNetworkSwitch() {
        pending_network_switch_ = true;
        if (network_switch_timer_ == nullptr) {
            const esp_timer_create_args_t timer_args = {
                .callback = NetworkSwitchConfirmTimeout,
                .arg = this,
                .dispatch_method = ESP_TIMER_TASK,
                .name = "network_switch_confirm",
                .skip_unhandled_events = true,
            };
            ESP_ERROR_CHECK(esp_timer_create(&timer_args, &network_switch_timer_));
        }
        esp_timer_stop(network_switch_timer_);
        ESP_ERROR_CHECK(esp_timer_start_once(network_switch_timer_, 5 * 1000000ULL));
        display_->ShowNotification(
            GetNetworkType() == NetworkType::WIFI ? "切换4G？短按音量+确认" : "切换WiFi？短按音量+确认",
            2000);
    }

    void ConfirmNetworkSwitch() {
        if (!pending_network_switch_) {
            return;
        }
        pending_network_switch_ = false;
        if (network_switch_timer_ != nullptr) {
            esp_timer_stop(network_switch_timer_);
        }
        display_->ShowNotification(GetNetworkType() == NetworkType::WIFI
                                       ? Lang::Strings::SWITCH_TO_4G_NETWORK
                                       : Lang::Strings::SWITCH_TO_WIFI_NETWORK,
                                   2000);
        xTaskCreate(
            [](void* arg) {
                static_cast<CustomBoard*>(arg)->SwitchNetworkType();
                vTaskDelete(nullptr);
            },
            "net_switch", 4096, this, 2, nullptr);
    }

    void InitializeModem() {
        // Q6/Q7 invert the active-low PWR_ON/OFF and RESET inputs.
        constexpr uint32_t pins = MOD_RST_EXIO | MOD_PWRON_EXIO;
        ESP_ERROR_CHECK(esp_io_expander_set_dir(io_expander, pins, IO_EXPANDER_OUTPUT));
        ESP_ERROR_CHECK(esp_io_expander_set_level(io_expander, pins, 0));
        if (GetNetworkType() == NetworkType::ML307) {
            ESP_ERROR_CHECK(esp_io_expander_set_level(io_expander, MOD_PWRON_EXIO, 1));
            vTaskDelay(pdMS_TO_TICKS(1000));
            ESP_ERROR_CHECK(esp_io_expander_set_level(io_expander, MOD_PWRON_EXIO, 0));
        }
    }

    void InitializeButtons() {
        instance_ = this;
        InitializeButtonsCustom();

        // Boot Button
        button_config_t boot_btn_config = {
            .long_press_time = 2000,
            .short_press_time = 0,
        };
        boot_btn_driver_ = (button_driver_t*)calloc(1, sizeof(button_driver_t));
        ESP_ERROR_CHECK(boot_btn_driver_ ? ESP_OK : ESP_ERR_NO_MEM);
        boot_btn_driver_->enable_power_save = false;
        boot_btn_driver_->del = [](button_driver_t* driver) -> esp_err_t {
            free(driver);
            return ESP_OK;
        };
        boot_btn_driver_->get_key_level = [](button_driver_t* button_driver) -> uint8_t {
            return !gpio_get_level(BOOT_BUTTON_GPIO);
        };
        ESP_ERROR_CHECK(iot_button_create(&boot_btn_config, boot_btn_driver_, &boot_btn));
        iot_button_register_cb(
            boot_btn, BUTTON_SINGLE_CLICK, nullptr,
            [](void* button_handle, void* usr_data) {
                auto self = static_cast<CustomBoard*>(usr_data);
                auto& app = Application::GetInstance();
                if (self->GetNetworkType() == NetworkType::WIFI &&
                    app.GetDeviceState() == kDeviceStateStarting) {
                    static_cast<WifiBoard&>(self->GetCurrentBoard()).EnterWifiConfigMode();
                    return;
                }
                app.ToggleChatState();
            },
            this);

        iot_button_register_cb(
            boot_btn, BUTTON_LONG_PRESS_START, nullptr,
            [](void* button_handle, void* usr_data) {
                // 切网会等待提示显示后重启，避免阻塞按键扫描。
                xTaskCreate(
                    [](void* arg) {
                        static_cast<CustomBoard*>(arg)->SwitchNetworkType();
                        vTaskDelete(nullptr);
                    },
                    "net_switch", 4096, usr_data, 2, nullptr);
            },
            this);

        // Power Button
        button_config_t pwr_btn_config = {
            .long_press_time = 2600,
            .short_press_time = 0,
        };
        pwr_btn_driver_ = (button_driver_t*)calloc(1, sizeof(button_driver_t));
        ESP_ERROR_CHECK(pwr_btn_driver_ ? ESP_OK : ESP_ERR_NO_MEM);
        pwr_btn_driver_->enable_power_save = false;
        pwr_btn_driver_->del = boot_btn_driver_->del;
        pwr_btn_driver_->get_key_level = [](button_driver_t* button_driver) -> uint8_t {
            return !gpio_get_level(PWR_BUTTON_GPIO);
        };
        ESP_ERROR_CHECK(iot_button_create(&pwr_btn_config, pwr_btn_driver_, &pwr_btn));
        iot_button_register_cb(
            pwr_btn, BUTTON_LONG_PRESS_START, nullptr, [](void*, void* usr_data) {
                xTaskCreate(
                    [](void* arg) {
                        static_cast<CustomBoard*>(arg)->Shutdown();
                        vTaskDelete(nullptr);
                    },
                    "power_shutdown", 4096, usr_data, 5, nullptr);
            },
            this);

        // Volume Buttons
        button_config_t vol_up_btn_config = {
            .long_press_time = 3000,
            .short_press_time = 0,
        };
        button_config_t vol_down_btn_config = {
            .long_press_time = 2000,
            .short_press_time = 0,
        };
        // 音量键驱动是板卡成员，删除按键时无需释放。
        vol_up_btn_driver_.del = [](button_driver_t*) -> esp_err_t { return ESP_OK; };
        vol_down_btn_driver_.del = vol_up_btn_driver_.del;
        vol_up_btn_driver_.get_key_level = [](button_driver_t*) -> uint8_t {
            return instance_->GetKeyLevel(KEY_1_EXIO);
        };
        vol_down_btn_driver_.get_key_level = [](button_driver_t*) -> uint8_t {
            return instance_->GetKeyLevel(KEY_2_EXIO);
        };
        ESP_ERROR_CHECK(iot_button_create(&vol_up_btn_config, &vol_up_btn_driver_, &vol_up_btn));
        ESP_ERROR_CHECK(iot_button_create(&vol_down_btn_config, &vol_down_btn_driver_, &vol_down_btn));
        iot_button_register_cb(
            vol_up_btn, BUTTON_SINGLE_CLICK, nullptr,
            [](void*, void* usr_data) {
                auto self = static_cast<CustomBoard*>(usr_data);
                if (self->pending_network_switch_) {
                    self->ConfirmNetworkSwitch();
                } else {
                    self->ChangeVolume(10);
                }
            },
            this);
        iot_button_register_cb(
            vol_up_btn, BUTTON_LONG_PRESS_START, nullptr,
            [](void*, void* usr_data) { static_cast<CustomBoard*>(usr_data)->RequestNetworkSwitch(); },
            this);
        iot_button_register_cb(
            vol_down_btn, BUTTON_SINGLE_CLICK, nullptr,
            [](void*, void* usr_data) { static_cast<CustomBoard*>(usr_data)->ChangeVolume(-10); },
            this);
        iot_button_register_cb(
            vol_down_btn, BUTTON_LONG_PRESS_START, nullptr,
            [](void*, void* usr_data) { static_cast<CustomBoard*>(usr_data)->Mute(); },
            this);
    }

public:
    CustomBoard()
        : DualNetworkBoard(ML307_TX_PIN, ML307_RX_PIN, ML307_DTR_PIN, DEFAULT_NETWORK_TYPE) {
        // 初始化外设前先拉高电源保持引脚。
        BajiPower::SetPowerHold(PWR_Control_PIN, true);
        InitializeI2c();
        InitializeTca9554();
        InitializeModem();
        InitializeSpi();
        Initializest77916Display();
        InitializeButtons();
        GetBacklight()->RestoreBrightness();
    }

    virtual AudioCodec* GetAudioCodec() override {
        static BajiAudioCodec audio_codec(i2c_bus_, io_expander);
        return &audio_codec;
    }

    virtual Display* GetDisplay() override { return display_; }

    virtual Backlight* GetBacklight() override {
        static PwmBacklight backlight(DISPLAY_BACKLIGHT_PIN, DISPLAY_BACKLIGHT_OUTPUT_INVERT);
        return &backlight;
    }
};

DECLARE_BOARD(CustomBoard);

CustomBoard* CustomBoard::instance_ = nullptr;
