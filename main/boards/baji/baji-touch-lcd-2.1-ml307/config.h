#ifndef _BOARD_CONFIG_H_
#define _BOARD_CONFIG_H_

#include <driver/gpio.h>
#include <driver/i2c_master.h>
#include <driver/spi_master.h>
#include <esp_io_expander_tca9554.h>

// 默认网络：1 = 4G（ML307），0 = Wi-Fi；NVS 已保存的网络选择优先。
#define DEFAULT_NETWORK_TYPE 0

/* ==================== 音频配置 ==================== */
#define AUDIO_INPUT_SAMPLE_RATE  24000
#define AUDIO_OUTPUT_SAMPLE_RATE 24000

/* ==================== 按键配置 ==================== */
#define BOOT_BUTTON_GPIO        GPIO_NUM_0    // BOOT 键，低电平有效

/* ==================== 电源配置 ==================== */
#define PWR_BUTTON_GPIO         GPIO_NUM_2    // 电源键，低电平有效
#define PWR_Control_PIN         GPIO_NUM_1    // 输出高电平保持供电

/* ==================== 音频 Codec 配置 ==================== */
#define AUDIO_I2S_GPIO_MCLK     GPIO_NUM_45
#define AUDIO_I2S_GPIO_BCLK     GPIO_NUM_41
#define AUDIO_I2S_GPIO_WS       GPIO_NUM_46
#define AUDIO_I2S_GPIO_DOUT     GPIO_NUM_42   // 发送至 ES8311
#define AUDIO_I2S_GPIO_DIN      GPIO_NUM_40   // 接收 ES8311 的录音数据
#define AUDIO_I2S_MIC_GPIO_DIN  GPIO_NUM_39   // 预留给数字麦克风

// ES8311 的 CE 接地，7 位地址为 0x18，驱动使用左移一位后的 0x30。
#define AUDIO_CODEC_ES8311_ADDR ES8311_CODEC_DEFAULT_ADDR

/* ==================== I2C 总线配置 ==================== */
#define I2C_PORT            I2C_NUM_0
#define I2C_SCL_IO          GPIO_NUM_7
#define I2C_SDA_IO          GPIO_NUM_6

/* ==================== TCA9554 IO 扩展配置 ==================== */
#define I2C_ADDRESS         ESP_IO_EXPANDER_I2C_TCA9554_ADDRESS_000
#define EX_INT_GPIO         GPIO_NUM_21       // 扩展口中断，低电平有效

#define KEY_1_EXIO          IO_EXPANDER_PIN_NUM_2   // 音量加，低电平有效
#define KEY_2_EXIO          IO_EXPANDER_PIN_NUM_3   // 音量减，低电平有效
#define PA_SD_EXIO          IO_EXPANDER_PIN_NUM_5   // 功放使能，高电平有效
#define RUN_LED_EXIO        IO_EXPANDER_PIN_NUM_6   // 运行指示灯，高电平点亮
#define LCD_RST_EXIO        IO_EXPANDER_PIN_NUM_7   // 屏幕与触摸共用复位，低电平有效

/* ==================== 显示配置 ==================== */
#define DISPLAY_WIDTH       360
#define DISPLAY_HEIGHT      360
#define DISPLAY_MIRROR_X    false
#define DISPLAY_MIRROR_Y    false
#define DISPLAY_SWAP_XY     false

#define QSPI_LCD_H_RES           360
#define QSPI_LCD_V_RES           360
#define QSPI_LCD_BIT_PER_PIXEL   16

#define QSPI_LCD_HOST           SPI2_HOST
#define QSPI_PIN_NUM_LCD_PCLK   GPIO_NUM_12
#define QSPI_PIN_NUM_LCD_CS     GPIO_NUM_10
#define QSPI_PIN_NUM_LCD_DATA0  GPIO_NUM_11
#define QSPI_PIN_NUM_LCD_DATA1  GPIO_NUM_13
#define QSPI_PIN_NUM_LCD_DATA2  GPIO_NUM_14
#define QSPI_PIN_NUM_LCD_DATA3  GPIO_NUM_9
#define QSPI_PIN_NUM_LCD_RST    GPIO_NUM_NC   // 复位由 LCD_RST_EXIO 控制
#define QSPI_PIN_NUM_LCD_BL     GPIO_NUM_15   // 背光 PWM
#define QSPI_PIN_NUM_LCD_TE     GPIO_NUM_8    // 预留帧同步信号

#define DISPLAY_OFFSET_X  0
#define DISPLAY_OFFSET_Y  0

/* ==================== 触摸配置（预留） ==================== */
#define TP_PORT          I2C_PORT
#define TP_PIN_NUM_SDA   I2C_SDA_IO
#define TP_PIN_NUM_SCL   I2C_SCL_IO
#define TP_PIN_NUM_RST   GPIO_NUM_NC
#define TP_PIN_NUM_INT   GPIO_NUM_17
#define TP_RST_EXIO      LCD_RST_EXIO

/* ==================== 背光配置 ==================== */
#define DISPLAY_BACKLIGHT_PIN           QSPI_PIN_NUM_LCD_BL
#define DISPLAY_BACKLIGHT_OUTPUT_INVERT false

/* ==================== UART / 4G 配置 ==================== */
#define ML307_TX_PIN        GPIO_NUM_47
#define ML307_RX_PIN        GPIO_NUM_48
#define ML307_DTR_PIN       GPIO_NUM_38

// P0、P1 输出高电平时，Q7、Q6 分别拉低模组的复位脚和开机脚。
#define MOD_RST_EXIO        IO_EXPANDER_PIN_NUM_0   // 模组复位
#define MOD_PWRON_EXIO      IO_EXPANDER_PIN_NUM_1   // 模组开机脉冲

/* ==================== QSPI 总线配置 ==================== */
#define TAIJIPI_ST77916_PANEL_BUS_QSPI_CONFIG(sclk, d0, d1, d2, d3, max_trans_sz) \
    {                                                                             \
        .data0_io_num    = d0,                                                    \
        .data1_io_num    = d1,                                                    \
        .sclk_io_num     = sclk,                                                  \
        .data2_io_num    = d2,                                                    \
        .data3_io_num    = d3,                                                    \
        .max_transfer_sz = max_trans_sz,                                          \
    }

#endif  // _BOARD_CONFIG_H_
