#ifndef ML307_BOARD_H
#define ML307_BOARD_H

#include <at_modem.h>
#include <atomic>
#include <memory>
#include "board.h"

class Ml307Board : public Board {
protected:
    std::unique_ptr<AtModem> modem_;
    std::atomic<bool> network_task_running_{false};
    std::atomic<bool> network_active_{false};
    std::atomic<bool> registered_{false};
    gpio_num_t tx_pin_;
    gpio_num_t rx_pin_;
    gpio_num_t dtr_pin_;
    NetworkEventCallback network_event_callback_;

    virtual std::string GetBoardJson() override;

    // Internal helper to trigger network event callback
    void OnNetworkEvent(NetworkEvent event, const std::string& data = "");
    
    // Network initialization task (runs in FreeRTOS task)
    void StartNetworkTask();
    bool NetworkTask();

public:
    Ml307Board(gpio_num_t tx_pin, gpio_num_t rx_pin, gpio_num_t dtr_pin = GPIO_NUM_NC);
    virtual std::string GetBoardType() override;
    virtual void StartNetwork() override;
    // 停止注网重试，但保留串口连接与已完成的注册。
    void StopNetwork() { network_active_ = false; }
    virtual void SetNetworkEventCallback(NetworkEventCallback callback) override;
    virtual NetworkInterface* GetNetwork() override;
    virtual const char* GetNetworkStateIcon() override;
    virtual void SetPowerSaveLevel(PowerSaveLevel level) override;
    virtual AudioCodec* GetAudioCodec() override { return nullptr; }
    virtual std::string GetDeviceStatusJson() override;
};

#endif // ML307_BOARD_H
