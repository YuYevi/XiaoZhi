#ifndef _BOARD_CONFIG_H_
#define _BOARD_CONFIG_H_

#include <driver/gpio.h>
#include <driver/i2c_master.h>
#include <driver/spi_master.h>
#include <esp_io_expander_tca9554.h>

// clang-format off
#define AUDIO_INPUT_SAMPLE_RATE  24000
#define AUDIO_OUTPUT_SAMPLE_RATE 24000

#define BOOT_BUTTON_GPIO        GPIO_NUM_0
#define PWR_BUTTON_GPIO         GPIO_NUM_2
#define PWR_Control_PIN         GPIO_NUM_1

#define AUDIO_I2S_GPIO_MCLK     GPIO_NUM_45
#define AUDIO_I2S_GPIO_BCLK     GPIO_NUM_41
#define AUDIO_I2S_GPIO_WS       GPIO_NUM_46
#define AUDIO_I2S_GPIO_DOUT     GPIO_NUM_42
#define AUDIO_I2S_GPIO_DIN      GPIO_NUM_40
#define AUDIO_I2S_MIC_GPIO_DIN  GPIO_NUM_39

// ES8311 CE is high. esp_codec_dev expects the address shifted left by one.
#define AUDIO_CODEC_ES8311_ADDR (0x19U << 1)

#define I2C_PORT            I2C_NUM_0
#define I2C_SCL_IO          GPIO_NUM_7
#define I2C_SDA_IO          GPIO_NUM_6

#define I2C_ADDRESS         ESP_IO_EXPANDER_I2C_TCA9554_ADDRESS_000

#define EX_INT_GPIO         GPIO_NUM_21
#define KEY_1_EXIO          IO_EXPANDER_PIN_NUM_2
#define KEY_2_EXIO          IO_EXPANDER_PIN_NUM_3
#define PA_SD_EXIO          IO_EXPANDER_PIN_NUM_5
#define RUN_LED_EXIO        IO_EXPANDER_PIN_NUM_6
#define LCD_RST_EXIO        IO_EXPANDER_PIN_NUM_7

#define DISPLAY_WIDTH       360
#define DISPLAY_HEIGHT      360
#define DISPLAY_MIRROR_X    false
#define DISPLAY_MIRROR_Y    false
#define DISPLAY_SWAP_XY     false

#define QSPI_LCD_H_RES           DISPLAY_WIDTH
#define QSPI_LCD_V_RES           DISPLAY_HEIGHT
#define QSPI_LCD_BIT_PER_PIXEL   16

#define QSPI_LCD_HOST           SPI2_HOST
#define QSPI_PIN_NUM_LCD_PCLK   GPIO_NUM_12
#define QSPI_PIN_NUM_LCD_CS     GPIO_NUM_10
#define QSPI_PIN_NUM_LCD_DATA0  GPIO_NUM_11
#define QSPI_PIN_NUM_LCD_DATA1  GPIO_NUM_13
#define QSPI_PIN_NUM_LCD_DATA2  GPIO_NUM_14
#define QSPI_PIN_NUM_LCD_DATA3  GPIO_NUM_9
#define QSPI_PIN_NUM_LCD_RST    GPIO_NUM_NC
#define QSPI_PIN_NUM_LCD_BL     GPIO_NUM_15
#define QSPI_PIN_NUM_LCD_TE     GPIO_NUM_8

#define DISPLAY_OFFSET_X  0
#define DISPLAY_OFFSET_Y  0

// Reserved only. FPC pins 25 and 39 share the expander reset line.
#define TP_PORT          I2C_PORT
#define TP_PIN_NUM_SDA   I2C_SDA_IO
#define TP_PIN_NUM_SCL   I2C_SCL_IO
#define TP_PIN_NUM_RST   GPIO_NUM_NC
#define TP_PIN_NUM_INT   GPIO_NUM_17
#define TP_RST_EXIO      LCD_RST_EXIO

#define DISPLAY_BACKLIGHT_PIN           QSPI_PIN_NUM_LCD_BL
#define DISPLAY_BACKLIGHT_OUTPUT_INVERT false

#define ML307_TX_PIN        GPIO_NUM_47
#define ML307_RX_PIN        GPIO_NUM_48
#define ML307_DTR_PIN       GPIO_NUM_38
#define MOD_RST_EXIO        IO_EXPANDER_PIN_NUM_0
#define MOD_PWRON_EXIO      IO_EXPANDER_PIN_NUM_1

#define TAIJIPI_ST77916_PANEL_BUS_QSPI_CONFIG(sclk, d0, d1, d2, d3, max_trans_sz) \
    {                                                                             \
        .data0_io_num = d0,                                                       \
        .data1_io_num = d1,                                                       \
        .sclk_io_num = sclk,                                                      \
        .data2_io_num = d2,                                                       \
        .data3_io_num = d3,                                                       \
        .max_transfer_sz = max_trans_sz,                                          \
    }
// clang-format on

#endif  // _BOARD_CONFIG_H_
