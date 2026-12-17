#ifndef _BOARD_CONFIG_H_
#define _BOARD_CONFIG_H_

#include <driver/gpio.h>
#include <driver/spi_master.h>

// 按键与电源保持
#define BOOT_BUTTON_GPIO GPIO_NUM_0    // 下载按键，不注册应用层操作。
#define KEY_ON_BUTTON_GPIO GPIO_NUM_2  // 电源按键，低电平有效。
#define POWER_HOLD_GPIO GPIO_NUM_1     // 高电平保持系统供电。

// 扩展 IO 按键：均为低电平有效。
#define KEY_1_EXPANDER_PIN IO_EXPANDER_PIN_NUM_2
#define KEY_2_EXPANDER_PIN IO_EXPANDER_PIN_NUM_3

// 音频采样率（单位：Hz）
#define AUDIO_INPUT_SAMPLE_RATE 24000
#define AUDIO_OUTPUT_SAMPLE_RATE 24000

// I2S 音频接口
#define AUDIO_I2S_GPIO_MCLK GPIO_NUM_45
#define AUDIO_I2S_GPIO_BCLK GPIO_NUM_41
#define AUDIO_I2S_GPIO_WS GPIO_NUM_46
#define AUDIO_I2S_GPIO_DIN GPIO_NUM_40
#define AUDIO_I2S_GPIO_DOUT GPIO_NUM_42

// 编解码器配置：功放使能由扩展 IO 管理。
#define AUDIO_CODEC_PA_PIN GPIO_NUM_NC
#define AUDIO_CODEC_ES8311_ADDR ES8311_CODEC_DEFAULT_ADDR

// I2C 总线：供触摸、音频编解码器和扩展 IO 共用。
#define I2C_SCL_IO GPIO_NUM_7
#define I2C_SDA_IO GPIO_NUM_6
#define I2C_ADDRESS ESP_IO_EXPANDER_I2C_TCA9554_ADDRESS_000

// 屏幕显示尺寸
#define DISPLAY_WIDTH 360
#define DISPLAY_HEIGHT 360

// 显示方向：触摸坐标使用同一组设置。
#define DISPLAY_MIRROR_X false
#define DISPLAY_MIRROR_Y false
#define DISPLAY_SWAP_XY false

// 屏幕传输尺寸与像素格式
#define QSPI_LCD_H_RES (360)
#define QSPI_LCD_V_RES (360)
#define QSPI_LCD_BIT_PER_PIXEL (16)

// 屏幕 QSPI 接口配置
#define QSPI_LCD_HOST SPI2_HOST
#define QSPI_PIN_NUM_LCD_PCLK GPIO_NUM_12
#define QSPI_PIN_NUM_LCD_CS GPIO_NUM_10
#define QSPI_PIN_NUM_LCD_DATA0 GPIO_NUM_11
#define QSPI_PIN_NUM_LCD_DATA1 GPIO_NUM_13
#define QSPI_PIN_NUM_LCD_DATA2 GPIO_NUM_14
#define QSPI_PIN_NUM_LCD_DATA3 GPIO_NUM_9

// 屏幕控制引脚：屏幕与触摸共用扩展 IO 复位。
#define QSPI_PIN_NUM_LCD_RST GPIO_NUM_NC
#define QSPI_PIN_NUM_LCD_BL GPIO_NUM_15
#define QSPI_PIN_NUM_LCD_TE GPIO_NUM_8

// 显示区域偏移
#define DISPLAY_OFFSET_X 0
#define DISPLAY_OFFSET_Y 0

// 触摸接口：复用共享 I2C 总线，复位由扩展 IO 控制。
#define TP_PORT (I2C_NUM_0)
#define TP_PIN_NUM_SDA (I2C_SDA_IO)
#define TP_PIN_NUM_SCL (I2C_SCL_IO)
#define TP_PIN_NUM_RST (GPIO_NUM_NC)
#define TP_PIN_NUM_INT (GPIO_NUM_17)

// 背光 PWM 控制
#define DISPLAY_BACKLIGHT_PIN QSPI_PIN_NUM_LCD_BL
#define DISPLAY_BACKLIGHT_OUTPUT_INVERT false

// QSPI 总线初始化结构
#define TAIJIPI_ST77916_PANEL_BUS_QSPI_CONFIG(sclk, d0, d1, d2, d3, max_trans_sz) \
    {                                                                             \
        .data0_io_num = d0,                                                       \
        .data1_io_num = d1,                                                       \
        .sclk_io_num = sclk,                                                      \
        .data2_io_num = d2,                                                       \
        .data3_io_num = d3,                                                       \
        .max_transfer_sz = max_trans_sz,                                          \
    }

// ML307 串口接口（主控侧）
#define ML307_TX_PIN GPIO_NUM_47   // 连接模组接收端。
#define ML307_RX_PIN GPIO_NUM_48   // 连接模组发送端。
#define ML307_DTR_PIN GPIO_NUM_38  // 模组串口休眠控制。

#endif  // _BOARD_CONFIG_H_
