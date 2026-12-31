#include "power_manager.h"

#include <esp_attr.h>
#include <esp_sleep.h>

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

namespace {

RTC_DATA_ATTR bool power_off_requested = false;
constexpr int kPowerKeyHoldMsToBoot = 3000;

void ConfigurePowerKeyInput(gpio_num_t power_key_gpio) {
    gpio_config_t config = {};
    config.intr_type = GPIO_INTR_DISABLE;
    config.mode = GPIO_MODE_INPUT;
    config.pin_bit_mask = 1ULL << power_key_gpio;
    config.pull_down_en = GPIO_PULLDOWN_DISABLE;
    config.pull_up_en = GPIO_PULLUP_ENABLE;
    ESP_ERROR_CHECK(gpio_config(&config));
}

void PowerOffAndSleep(gpio_num_t power_key_gpio, gpio_num_t power_control_gpio) {
    ConfigurePowerKeyInput(power_key_gpio);
    BajiPower::SetPowerHold(power_control_gpio, false);
    ESP_ERROR_CHECK(esp_sleep_enable_ext1_wakeup(
        1ULL << power_key_gpio, ESP_EXT1_WAKEUP_ANY_LOW));
    esp_deep_sleep_start();
}

}  // namespace

namespace BajiPower {

void SetPowerHold(gpio_num_t power_control_gpio, bool enabled) {
    gpio_config_t config = {};
    config.intr_type = GPIO_INTR_DISABLE;
    config.mode = GPIO_MODE_OUTPUT;
    config.pin_bit_mask = 1ULL << power_control_gpio;
    config.pull_down_en = GPIO_PULLDOWN_ENABLE;
    config.pull_up_en = GPIO_PULLUP_DISABLE;
    ESP_ERROR_CHECK(gpio_config(&config));
    ESP_ERROR_CHECK(gpio_set_level(power_control_gpio, enabled ? 1 : 0));
}

void BootPowerOnGate(gpio_num_t power_key_gpio, gpio_num_t power_control_gpio) {
    const uint32_t wakeup_causes = esp_sleep_get_wakeup_causes();
    const bool woke_from_power_key =
        (wakeup_causes & (1U << ESP_SLEEP_WAKEUP_EXT0)) != 0 ||
        (wakeup_causes & (1U << ESP_SLEEP_WAKEUP_EXT1)) != 0;
    if (!woke_from_power_key && !power_off_requested) {
        return;
    }

    ConfigurePowerKeyInput(power_key_gpio);
    for (;;) {
        // 短按只会唤醒芯片，继续保持关机状态，直到按键持续按满开机判定时长。
        while (gpio_get_level(power_key_gpio)) {
            vTaskDelay(pdMS_TO_TICKS(20));
        }

        int held_ms = 0;
        while (!gpio_get_level(power_key_gpio) && held_ms < kPowerKeyHoldMsToBoot) {
            vTaskDelay(pdMS_TO_TICKS(20));
            held_ms += 20;
        }
        if (held_ms >= kPowerKeyHoldMsToBoot) {
            SetPowerHold(power_control_gpio, true);
            power_off_requested = false;
            while (!gpio_get_level(power_key_gpio)) {
                vTaskDelay(pdMS_TO_TICKS(20));
            }
            return;
        }

        PowerOffAndSleep(power_key_gpio, power_control_gpio);
    }
}

void Shutdown(gpio_num_t power_key_gpio, gpio_num_t power_control_gpio,
              const std::function<void()>& prepare_for_shutdown) {
    power_off_requested = true;
    if (prepare_for_shutdown) {
        prepare_for_shutdown();
    }

    while (!gpio_get_level(power_key_gpio)) {
        vTaskDelay(pdMS_TO_TICKS(50));
    }
    vTaskDelay(pdMS_TO_TICKS(50));
    PowerOffAndSleep(power_key_gpio, power_control_gpio);
}

}  // namespace BajiPower
