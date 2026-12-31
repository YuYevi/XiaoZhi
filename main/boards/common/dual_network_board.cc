#include "dual_network_board.h"
#include <esp_log.h>
#include "application.h"
#include "assets/lang_config.h"
#include "audio_codec.h"
#include "display.h"
#include "settings.h"

static const char *TAG = "DualNetworkBoard";

DualNetworkBoard::DualNetworkBoard(gpio_num_t ml307_tx_pin, gpio_num_t ml307_rx_pin, gpio_num_t ml307_dtr_pin, int32_t default_net_type) 
    : Board(), 
      ml307_tx_pin_(ml307_tx_pin), 
      ml307_rx_pin_(ml307_rx_pin), 
      ml307_dtr_pin_(ml307_dtr_pin) {
    
    // 从Settings加载网络类型
    network_type_ = LoadNetworkTypeFromSettings(default_net_type);
    
    // 只初始化当前网络类型对应的板卡
    InitializeBoard(network_type_);
}

NetworkType DualNetworkBoard::LoadNetworkTypeFromSettings(int32_t default_net_type) {
    Settings settings("network", true);
    int network_type = settings.GetInt("type", default_net_type); // 默认使用ML307 (1)
    return network_type == 1 ? NetworkType::ML307 : NetworkType::WIFI;
}

void DualNetworkBoard::SaveNetworkTypeToSettings(NetworkType type) {
    Settings settings("network", true);
    int network_type = (type == NetworkType::ML307) ? 1 : 0;
    settings.SetInt("type", network_type);
}

void DualNetworkBoard::InitializeBoard(NetworkType type) {
    if (type == NetworkType::ML307 && !ml307_board_) {
        ml307_board_ = std::make_unique<Ml307Board>(ml307_tx_pin_, ml307_rx_pin_, ml307_dtr_pin_);
        BindEvents(*ml307_board_, type);
    } else if (type == NetworkType::WIFI && !wifi_board_) {
        wifi_board_ = std::make_unique<WifiBoard>();
        BindEvents(*wifi_board_, type);
    }
}

void DualNetworkBoard::BindEvents(Board& board, NetworkType source) {
    board.SetNetworkEventCallback([this, source](NetworkEvent event, const std::string& data) {
        const auto generation = route_generation_.load();
        if ((generation & 1) || source != GetNetworkType()) {
            return;
        }
        Application::GetInstance().Schedule([this, generation, event, data]() {
            if (generation == route_generation_ && network_callback_) {
                network_callback_(event, data);
            }
        });
    });
}

bool DualNetworkBoard::SwitchNetworkInPlace(std::function<void()> power_on_modem) {
    if (switching_.exchange(true)) {
        return false;
    }
    const auto next =
        GetNetworkType() == NetworkType::WIFI ? NetworkType::ML307 : NetworkType::WIFI;
    auto& app = Application::GetInstance();
    ++route_generation_;
    if (!app.SwitchNetwork([this, next, power_on_modem = std::move(power_on_modem)]() {
            InitializeBoard(next);
            if (next == NetworkType::ML307) {
                wifi_board_->StopNetwork();
                power_on_modem();
            } else {
                ml307_board_->StopNetwork();
            }
            SaveNetworkTypeToSettings(next);
            network_type_ = next;
            ++route_generation_;
            StartNetwork();
            switching_ = false;
        })) {
        --route_generation_;
        switching_ = false;
        return false;
    }
    if (next == NetworkType::ML307) {
        // 旧传输关闭期间，同样忽略 Wi-Fi 配网回调。
        wifi_board_->SuspendNetworkEvents();
    }
    ESP_LOGI(TAG, "Switching to %s without reboot", next == NetworkType::ML307 ? "4G" : "Wi-Fi");
    GetDisplay()->ShowNotification(next == NetworkType::ML307
                                       ? Lang::Strings::SWITCH_TO_4G_NETWORK
                                       : Lang::Strings::SWITCH_TO_WIFI_NETWORK);
    return true;
}

void DualNetworkBoard::SwitchNetworkType() {
    auto display = GetDisplay();
    if (network_type_ == NetworkType::WIFI) {    
        SaveNetworkTypeToSettings(NetworkType::ML307);
        display->ShowNotification(Lang::Strings::SWITCH_TO_4G_NETWORK);
    } else {
        SaveNetworkTypeToSettings(NetworkType::WIFI);
        display->ShowNotification(Lang::Strings::SWITCH_TO_WIFI_NETWORK);
    }
    vTaskDelay(pdMS_TO_TICKS(1000));

    // 重启前先熄屏并关闭编解码器输出，否则板卡重新初始化期间，LCD 可能显示传输到一半的残帧。
    if (auto* codec = GetAudioCodec()) {
        codec->EnableOutput(false);
    }
    if (auto* backlight = GetBacklight()) {
        backlight->SetBrightness(0);
    }
    // 背光由定时器渐变调节，等其降到 0 后再复位。
    vTaskDelay(pdMS_TO_TICKS(500));
    auto& app = Application::GetInstance();
    app.Reboot();
}

std::string DualNetworkBoard::GetBoardType() { return GetCurrentBoard().GetBoardType(); }

void DualNetworkBoard::StartNetwork() {
    auto display = Board::GetInstance().GetDisplay();
    
    if (network_type_ == NetworkType::WIFI) {
        display->SetStatus(Lang::Strings::CONNECTING);
    } else {
        display->SetStatus(Lang::Strings::DETECTING_MODULE);
    }
    GetCurrentBoard().StartNetwork();
}

void DualNetworkBoard::SetNetworkEventCallback(NetworkEventCallback callback) {
    network_callback_ = std::move(callback);
}

NetworkInterface* DualNetworkBoard::GetNetwork() { return GetCurrentBoard().GetNetwork(); }

const char* DualNetworkBoard::GetNetworkStateIcon() {
    return GetCurrentBoard().GetNetworkStateIcon();
}

void DualNetworkBoard::SetPowerSaveLevel(PowerSaveLevel level) {
    GetCurrentBoard().SetPowerSaveLevel(level);
}

std::string DualNetworkBoard::GetBoardJson() { return GetCurrentBoard().GetBoardJson(); }

std::string DualNetworkBoard::GetDeviceStatusJson() {
    return GetCurrentBoard().GetDeviceStatusJson();
}
