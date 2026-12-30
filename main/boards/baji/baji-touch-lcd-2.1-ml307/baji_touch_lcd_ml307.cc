#include <algorithm>
#include <iterator>

#include <esp_lcd_panel_io.h>
#include <esp_lcd_panel_ops.h>

#include <esp_lcd_st77916.h>
#include "application.h"
#include "assets/lang_config.h"
#include "button.h"
#include "codecs/es8311_audio_codec.h"
#include "config.h"
#include "display/lcd_display.h"
#include "dual_network_board.h"

// Baji 2.1-inch QSPI panel, 360 x 360, RGB565.
static const st77916_lcd_init_cmd_t kBajiPanelInit[] = {
    {0xfe, (const uint8_t[]){0x00}, 0, 0},
    {0xef, (const uint8_t[]){0x00}, 0, 0},
    {0x80, (const uint8_t[]){0x19}, 1, 0},
    {0x82, (const uint8_t[]){0x09}, 1, 0},
    {0x83, (const uint8_t[]){0x03}, 1, 0},
    {0x88, (const uint8_t[]){0x00}, 1, 0},
    {0x89, (const uint8_t[]){0x38}, 1, 0},
    {0x8A, (const uint8_t[]){0x40}, 1, 0},
    {0x8B, (const uint8_t[]){0x0A}, 1, 0},
    {0x8C, (const uint8_t[]){0x00}, 1, 0},
    {0x81, (const uint8_t[]){0xFF}, 1, 0},
    {0x84, (const uint8_t[]){0xFF}, 1, 0},
    {0x85, (const uint8_t[]){0xFF}, 1, 0},
    {0x86, (const uint8_t[]){0xFF}, 1, 0},
    {0x87, (const uint8_t[]){0xFF}, 1, 0},
    {0x8E, (const uint8_t[]){0xFF}, 1, 0},
    {0x8F, (const uint8_t[]){0xFF}, 1, 0},
    {0x98, (const uint8_t[]){0x3E}, 1, 0},
    {0x99, (const uint8_t[]){0x3E}, 1, 0},
    {0x7D, (const uint8_t[]){0x72}, 1, 0},
    {0x70, (const uint8_t[]){0x02, 0x03, 0x03, 0x06, 0x03, 0x03, 0x09, 0x07, 0x09, 0x03}, 10, 0},
    {0x90, (const uint8_t[]){0x06, 0x06, 0x01, 0x01}, 4, 0},
    {0x93, (const uint8_t[]){0x02, 0xFF, 0x00}, 3, 0},
    {0xCB, (const uint8_t[]){0x02}, 1, 0},
    {0xFB, (const uint8_t[]){0x00, 0x00}, 2, 0},
    {0xF6, (const uint8_t[]){0xC0}, 1, 0},
    {0x6C, (const uint8_t[]){0x00, 0x00, 0x22, 0x00, 0xCC, 0x04, 0x58}, 7, 0},
    {0xAA, (const uint8_t[]){0x0B, 0x00}, 2, 0},
    {0xEC, (const uint8_t[]){0x07}, 1, 0},
    {0xF9, (const uint8_t[]){0x40}, 1, 0},
    {0xEB, (const uint8_t[]){0x01, 0x67}, 2, 0},
    {0x74, (const uint8_t[]){0x01, 0x60, 0x00, 0x00, 0x00, 0x00}, 6, 0},
    {0xB5, (const uint8_t[]){0x14, 0x14, 0x14}, 3, 0},
    {0x6E, (const uint8_t[]){0x0B, 0x0B, 0x09, 0x09, 0x13, 0x13, 0x11, 0x11, 0x16, 0x15, 0x01,
                             0x04, 0x00, 0x0D, 0x1D, 0x00, 0x00, 0x1D, 0x0D, 0x00, 0x04, 0x08,
                             0x15, 0x16, 0x12, 0x12, 0x14, 0x14, 0x0A, 0x0A, 0x0C, 0x0C},
     32, 0},
    {0x60, (const uint8_t[]){0x38, 0x1C, 0x13, 0x56}, 4, 0},
    {0x61, (const uint8_t[]){0xF8, 0x0A, 0x13, 0x56}, 4, 0},
    {0x62, (const uint8_t[]){0xF8, 0x0B, 0x13, 0x56}, 4, 0},
    {0x63, (const uint8_t[]){0x38, 0x1C, 0x13, 0x56}, 4, 0},
    {0x64, (const uint8_t[]){0x38, 0x20, 0x72, 0xF8, 0x13, 0x56}, 6, 0},
    {0x65, (const uint8_t[]){0x78, 0x1A, 0x70, 0x0B, 0x56, 0x13}, 6, 0},
    {0x66, (const uint8_t[]){0x38, 0x24, 0x72, 0xFC, 0x13, 0x56}, 6, 0},
    {0x68, (const uint8_t[]){0xB3, 0x08, 0x0E, 0x08, 0x0E, 0x0A, 0x0A}, 7, 0},
    {0x69, (const uint8_t[]){0xB3, 0x08, 0x0E, 0x08, 0x0E, 0x0A, 0x0A}, 7, 0},
    {0x6A, (const uint8_t[]){0x00, 0x00}, 2, 0},
    {0x3A, (const uint8_t[]){0x55}, 1, 0},
    {0x36, (const uint8_t[]){0x00}, 1, 0},
    {0x7C, (const uint8_t[]){0xB6, 0x29}, 2, 0},
    {0xAC, (const uint8_t[]){0x40}, 1, 0},
    {0xC3, (const uint8_t[]){0x1A}, 1, 0},
    {0xC4, (const uint8_t[]){0x24}, 1, 0},
    {0xC9, (const uint8_t[]){0x2F}, 1, 0},
    {0xF0, (const uint8_t[]){0x11, 0x17, 0x08, 0x06, 0x05, 0x38}, 6, 0},
    {0xF1, (const uint8_t[]){0x4D, 0x72, 0x72, 0x2D, 0x34, 0x8F}, 6, 0},
    {0xF2, (const uint8_t[]){0x11, 0x17, 0x08, 0x06, 0x05, 0x38}, 6, 0},
    {0xF3, (const uint8_t[]){0x4D, 0x72, 0x72, 0x2D, 0x34, 0x8F}, 6, 0},
    {0xB4, (const uint8_t[]){0x0A}, 1, 0},
    {0x35, (const uint8_t[]){0x00}, 1, 0},
    {0xFE, (const uint8_t[]){0x00}, 0, 0},
    {0xEE, (const uint8_t[]){0x00}, 0, 0},
    {0x11, (const uint8_t[]){0x00}, 0, 20},
    {0x29, (const uint8_t[]){0x00}, 0, 20},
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

class BajiTouchLcdMl307 : public DualNetworkBoard {
private:
    i2c_master_bus_handle_t i2c_bus_ = nullptr;
    LcdDisplay* display_ = nullptr;
    Button power_button_{PWR_BUTTON_GPIO, false, 5000};
    uint32_t key_levels_ = KEY_1_EXIO | KEY_2_EXIO;

    esp_io_expander_handle_t io_expander_ = nullptr;
    Button boot_button_{BOOT_BUTTON_GPIO, false, 2000};

    struct KeyDriver : button_driver_t {
        BajiTouchLcdMl307* board;
        uint32_t pin;
    };

    void InitializeI2c() {
        i2c_master_bus_config_t cfg = {
            .i2c_port = I2C_PORT,
            .sda_io_num = I2C_SDA_IO,
            .scl_io_num = I2C_SCL_IO,
            .clk_source = I2C_CLK_SRC_DEFAULT,
            .glitch_ignore_cnt = 7,
        };
        ESP_ERROR_CHECK(i2c_new_master_bus(&cfg, &i2c_bus_));
    }

    void InitializeTca9554() {
        ESP_ERROR_CHECK(esp_io_expander_new_i2c_tca9554(i2c_bus_, I2C_ADDRESS, &io_expander_));
        ESP_ERROR_CHECK(
            esp_io_expander_set_dir(io_expander_, KEY_1_EXIO | KEY_2_EXIO, IO_EXPANDER_INPUT));
        ESP_ERROR_CHECK(esp_io_expander_set_dir(
            io_expander_, PA_SD_EXIO | RUN_LED_EXIO | LCD_RST_EXIO, IO_EXPANDER_OUTPUT));
        ESP_ERROR_CHECK(esp_io_expander_set_level(io_expander_, PA_SD_EXIO | LCD_RST_EXIO, 0));
        ESP_ERROR_CHECK(esp_io_expander_set_level(io_expander_, RUN_LED_EXIO, 1));
        ESP_ERROR_CHECK(gpio_reset_pin(EX_INT_GPIO));
        ESP_ERROR_CHECK(gpio_set_direction(EX_INT_GPIO, GPIO_MODE_INPUT));
        ESP_ERROR_CHECK(gpio_set_pull_mode(EX_INT_GPIO, GPIO_PULLUP_ONLY));
        ESP_ERROR_CHECK(
            esp_io_expander_get_level(io_expander_, KEY_1_EXIO | KEY_2_EXIO, &key_levels_));
        vTaskDelay(pdMS_TO_TICKS(20));
        ESP_ERROR_CHECK(esp_io_expander_set_level(io_expander_, LCD_RST_EXIO, 1));
        vTaskDelay(pdMS_TO_TICKS(120));
    }

    void InitializeSpi() {
        spi_bus_config_t bus = {};
        bus.sclk_io_num = QSPI_PIN_NUM_LCD_PCLK;
        bus.data0_io_num = QSPI_PIN_NUM_LCD_DATA0;
        bus.data1_io_num = QSPI_PIN_NUM_LCD_DATA1;
        bus.data2_io_num = QSPI_PIN_NUM_LCD_DATA2;
        bus.data3_io_num = QSPI_PIN_NUM_LCD_DATA3;
        bus.max_transfer_sz = QSPI_LCD_H_RES * 80 * sizeof(uint16_t);
        ESP_ERROR_CHECK(spi_bus_initialize(QSPI_LCD_HOST, &bus, SPI_DMA_CH_AUTO));
    }

    void InitializeDisplay() {
        esp_lcd_panel_io_handle_t panel_io = nullptr;
        esp_lcd_panel_io_spi_config_t io_config = {
            .cs_gpio_num = QSPI_PIN_NUM_LCD_CS,
            .dc_gpio_num = GPIO_NUM_NC,
            .spi_mode = 0,
            .pclk_hz = 40 * 1000 * 1000,
            .trans_queue_depth = 10,
            .lcd_cmd_bits = 32,
            .lcd_param_bits = 8,
            .flags = {.quad_mode = true},
        };
        ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi(QSPI_LCD_HOST, &io_config, &panel_io));

        st77916_vendor_config_t vendor_config = {};
        vendor_config.init_cmds = kBajiPanelInit;
        vendor_config.init_cmds_size = std::size(kBajiPanelInit);
        vendor_config.flags.use_qspi_interface = 1;

        esp_lcd_panel_dev_config_t panel_config = {};
        panel_config.rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB;
        panel_config.bits_per_pixel = QSPI_LCD_BIT_PER_PIXEL;
        panel_config.reset_gpio_num = QSPI_PIN_NUM_LCD_RST;
        panel_config.vendor_config = &vendor_config;
        esp_lcd_panel_handle_t panel = nullptr;
        ESP_ERROR_CHECK(esp_lcd_new_panel_st77916(panel_io, &panel_config, &panel));
        // P7 already performed the hardware reset.
        ESP_ERROR_CHECK(esp_lcd_panel_init(panel));
        ESP_ERROR_CHECK(esp_lcd_panel_swap_xy(panel, DISPLAY_SWAP_XY));
        ESP_ERROR_CHECK(esp_lcd_panel_mirror(panel, DISPLAY_MIRROR_X, DISPLAY_MIRROR_Y));
        display_ = new SpiLcdDisplay(panel_io, panel, DISPLAY_WIDTH, DISPLAY_HEIGHT,
                                     DISPLAY_OFFSET_X, DISPLAY_OFFSET_Y, DISPLAY_MIRROR_X,
                                     DISPLAY_MIRROR_Y, DISPLAY_SWAP_XY);
    }

    button_handle_t CreateKey(uint32_t pin) {
        auto* driver = new KeyDriver{{}, this, pin};
        driver->get_key_level = [](button_driver_t* base) -> uint8_t {
            auto* key = static_cast<KeyDriver*>(base);
            auto* board = key->board;
            // Reading the input register clears INT for both active-low keys.
            if (!gpio_get_level(EX_INT_GPIO)) {
                uint32_t levels;
                if (esp_io_expander_get_level(board->io_expander_, KEY_1_EXIO | KEY_2_EXIO,
                                              &levels) == ESP_OK) {
                    board->key_levels_ = levels;
                }
            }
            return (board->key_levels_ & key->pin) == 0;
        };
        driver->del = [](button_driver_t* base) -> esp_err_t {
            delete static_cast<KeyDriver*>(base);
            return ESP_OK;
        };
        button_config_t config = {};
        button_handle_t handle = nullptr;
        ESP_ERROR_CHECK(iot_button_create(&config, driver, &handle));
        return handle;
    }

    void ChangeVolume(int delta) {
        Application::GetInstance().Schedule([this, delta]() {
            auto* codec = GetAudioCodec();
            int volume = std::clamp(codec->output_volume() + delta, 0, 100);
            codec->SetOutputVolume(volume);
            display_->ShowNotification(Lang::Strings::VOLUME + std::to_string(volume));
        });
    }

    void InitializeModem() {
        // Q6/Q7 invert the active-low PWR_ON/OFF and RESET inputs.
        constexpr uint32_t pins = MOD_RST_EXIO | MOD_PWRON_EXIO;
        ESP_ERROR_CHECK(esp_io_expander_set_dir(io_expander_, pins, IO_EXPANDER_OUTPUT));
        ESP_ERROR_CHECK(esp_io_expander_set_level(io_expander_, pins, 0));
        if (GetNetworkType() == NetworkType::ML307) {
            ESP_ERROR_CHECK(esp_io_expander_set_level(io_expander_, MOD_PWRON_EXIO, 1));
            vTaskDelay(pdMS_TO_TICKS(1000));
            ESP_ERROR_CHECK(esp_io_expander_set_level(io_expander_, MOD_PWRON_EXIO, 0));
        }
    }

    void InitializeButtons() {
        boot_button_.OnClick([this]() {
            auto& app = Application::GetInstance();
            if (GetNetworkType() == NetworkType::WIFI &&
                app.GetDeviceState() == kDeviceStateStarting) {
                static_cast<WifiBoard&>(GetCurrentBoard()).EnterWifiConfigMode();
                return;
            }
            app.ToggleChatState();
        });
        boot_button_.OnLongPress([this]() {
            // SwitchNetworkType waits for the notification before rebooting.
            xTaskCreate(
                [](void* arg) {
                    static_cast<BajiTouchLcdMl307*>(arg)->SwitchNetworkType();
                    vTaskDelete(nullptr);
                },
                "net_switch", 4096, this, 2, nullptr);
        });
        power_button_.OnLongPress([this]() {
            bool on = GetBacklight()->brightness() == 0;
            if (on) {
                GetBacklight()->RestoreBrightness();
            } else {
                GetBacklight()->SetBrightness(0);
            }
            gpio_set_level(PWR_Control_PIN, on);
        });
        static Button volume_up(CreateKey(KEY_1_EXIO));
        static Button volume_down(CreateKey(KEY_2_EXIO));
        volume_up.OnClick([this]() { ChangeVolume(10); });
        volume_down.OnClick([this]() { ChangeVolume(-10); });
    }

public:
    BajiTouchLcdMl307() : DualNetworkBoard(ML307_TX_PIN, ML307_RX_PIN, ML307_DTR_PIN) {
        ESP_ERROR_CHECK(gpio_reset_pin(PWR_Control_PIN));
        ESP_ERROR_CHECK(gpio_set_level(PWR_Control_PIN, 1));
        ESP_ERROR_CHECK(gpio_set_direction(PWR_Control_PIN, GPIO_MODE_OUTPUT));
        InitializeI2c();
        InitializeTca9554();
        InitializeModem();
        InitializeSpi();
        InitializeDisplay();
        InitializeButtons();
        GetBacklight()->RestoreBrightness();
    }

    AudioCodec* GetAudioCodec() override {
        static BajiAudioCodec codec(i2c_bus_, io_expander_);
        return &codec;
    }

    Display* GetDisplay() override { return display_; }

    Backlight* GetBacklight() override {
        static PwmBacklight backlight(DISPLAY_BACKLIGHT_PIN, DISPLAY_BACKLIGHT_OUTPUT_INVERT);
        return &backlight;
    }
};

DECLARE_BOARD(BajiTouchLcdMl307);
