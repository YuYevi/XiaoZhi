#pragma once

#include <functional>

#include <driver/gpio.h>

namespace BajiPower {

void BootPowerOnGate(gpio_num_t power_key_gpio, gpio_num_t power_control_gpio);
void SetPowerHold(gpio_num_t power_control_gpio, bool enabled);
bool PowerKeyLongPressAllowed(gpio_num_t power_key_gpio);
void Shutdown(gpio_num_t power_key_gpio, gpio_num_t power_control_gpio,
              const std::function<void()>& prepare_for_shutdown);

}  // namespace BajiPower
