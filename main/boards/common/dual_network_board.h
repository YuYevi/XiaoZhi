#ifndef DUAL_NETWORK_BOARD_H
#define DUAL_NETWORK_BOARD_H

#include <atomic>
#include <memory>
#include "board.h"
#include "ml307_board.h"
#include "wifi_board.h"

//enum NetworkType
enum class NetworkType {
    WIFI,
    ML307
};

// 双网络板卡类，可以在WiFi和ML307之间切换
class DualNetworkBoard : public Board {
private:
    // 板卡驱动一旦创建即常驻：回调和 socket 的生命周期可能跨越一次网络选择。
    std::unique_ptr<WifiBoard> wifi_board_;
    std::unique_ptr<Ml307Board> ml307_board_;
    std::atomic<NetworkType> network_type_;
    std::atomic<bool> switching_{false};
    // 奇数代表示旧路由正在退役，期间压制事件。
    std::atomic<uint32_t> route_generation_{0};
    NetworkEventCallback network_callback_;
    void BindEvents(Board& board, NetworkType source);

    // ML307的引脚配置
    gpio_num_t ml307_tx_pin_;
    gpio_num_t ml307_rx_pin_;
    gpio_num_t ml307_dtr_pin_;
    
    // 从Settings加载网络类型
    NetworkType LoadNetworkTypeFromSettings(int32_t default_net_type);
    
    // 保存网络类型到Settings
    void SaveNetworkTypeToSettings(NetworkType type);

    void InitializeBoard(NetworkType type);

protected:
    // 供支持运行时模组电源控制的板卡选用。须在应用主任务上调用。
    bool SwitchNetworkInPlace(std::function<void()> power_on_modem);
    bool IsSwitchingNetwork() const { return switching_; }
    WifiBoard* GetActiveWifiBoard() const {
        return GetNetworkType() == NetworkType::WIFI ? wifi_board_.get() : nullptr;
    }

public:
    DualNetworkBoard(gpio_num_t ml307_tx_pin, gpio_num_t ml307_rx_pin, gpio_num_t ml307_dtr_pin = GPIO_NUM_NC, int32_t default_net_type = 1);
    virtual ~DualNetworkBoard() = default;
 
    // 切换网络类型
    void SwitchNetworkType();
    
    // 获取当前网络类型
    NetworkType GetNetworkType() const { return network_type_; }
    
    // 获取当前活动的板卡引用
    Board& GetCurrentBoard() const {
        if (GetNetworkType() == NetworkType::WIFI) {
            return *wifi_board_;
        }
        return *ml307_board_;
    }

    // 重写Board接口
    virtual std::string GetBoardType() override;
    virtual void StartNetwork() override;
    virtual void SetNetworkEventCallback(NetworkEventCallback callback) override;
    virtual NetworkInterface* GetNetwork() override;
    virtual const char* GetNetworkStateIcon() override;
    virtual void SetPowerSaveLevel(PowerSaveLevel level) override;
    virtual std::string GetBoardJson() override;
    virtual std::string GetDeviceStatusJson() override;
};

#endif  // DUAL_NETWORK_BOARD_H
