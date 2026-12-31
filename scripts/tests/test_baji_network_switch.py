"""Exercise the dual board and application handover with host network drivers."""

import os
import re
import shlex
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

from test_startup_wake_word_hint import definition


MAIN = Path(__file__).resolve().parents[2] / "main"
COMMON = MAIN / "boards/common"
BAJI = MAIN / "boards/baji/baji-touch-lcd-2.1-ml307/baji_touch_lcd_ml307.cc"


class BajiNetworkSwitchTests(unittest.TestCase):
    def test_buttons(self):
        buttons = definition(BAJI.read_text(encoding="utf-8"), "void InitializeButtons()")
        bindings = re.findall(r"iot_button_register_cb\(\s*(\w+),\s*(BUTTON_\w+)", buttons)
        self.assertEqual([event for key, event in bindings if key == "boot_btn"],
                         ["BUTTON_SINGLE_CLICK"])
        self.assertIn(("vol_up_btn", "BUTTON_LONG_PRESS_START"), bindings)
        self.assertIn(("vol_up_btn", "BUTTON_SINGLE_CLICK"), bindings)

    def test_switch_and_reconnect(self):
        compiler = shlex.split(os.environ.get("CXX", "c++"))
        if not compiler or not shutil.which(compiler[0]):
            self.skipTest("requires a host C++17 compiler")
        app = (MAIN / "application.cc").read_text(encoding="utf-8")
        methods = "\n".join(definition(app, signature) for signature in (
            "bool Application::SwitchNetwork(",
            "void Application::HandleNetworkConnectedEvent()",
            "void Application::ActivationTask()",
            "void Application::HandleActivationDoneEvent()",
        ))
        power = definition(BAJI.read_text(encoding="utf-8"), "void PowerOnModem()")
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory)
            for name in ("dual_network_board.h", "dual_network_board.cc"):
                shutil.copyfile(COMMON / name, path / name)
            for name in ("board.h", "ml307_board.h", "wifi_board.h", "application.h",
                         "audio_codec.h", "settings.h", "assets/lang_config.h", "display.h"):
                (path / name).parent.mkdir(exist_ok=True)
                (path / name).touch()
            (path / "esp_log.h").write_text(
                "#define ESP_LOGI(...)\n#define ESP_LOGW(...)\n#define ESP_LOGE(...)\n")
            source = path / "test.cc"
            source.write_text(PLATFORM + methods + DRIVER.replace("/* POWER */", power),
                              encoding="utf-8")
            binary = path / "test"
            result = subprocess.run(
                compiler + ["-std=c++17", "-I", str(path), "-I", str(MAIN),
                            str(source), str(MAIN / "device_state_machine.cc"), "-o", str(binary)],
                capture_output=True, text=True)
            self.assertEqual(result.returncode, 0, result.stderr)
            for mode in ("mqtt", "websocket"):
                with self.subTest(mode=mode):
                    result = subprocess.run([str(binary), mode], capture_output=True, text=True)
                    self.assertEqual(result.returncode, 0, result.stderr)


PLATFORM = r'''
#include <cassert>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include "device_state_machine.h"
using TaskHandle_t = void*;
using Job = std::function<void()>;
Job worker;
bool fail_launch = false, websocket = false;
int saved = -1, pulses = 0, closed = 0, activations = 0, starts = 0, bits = 0;
enum { pdPASS = 1, pdTRUE = 1, portMAX_DELAY = 99, MAIN_EVENT_NETWORK_CONNECTED = 1,
       MAIN_EVENT_NETWORK_DISCONNECTED = 2, MAIN_EVENT_ERROR = 4,
       MAIN_EVENT_PROTOCOL_PENDING = 8, MAIN_EVENT_ACTIVATION_DONE = 16 };
int xTaskCreate(void (*entry)(void*), const char*, int, void* arg, int, TaskHandle_t* h) {
    if (fail_launch) return 0;
    assert(!worker);
    *h = arg;
    worker = [=] { entry(arg); };
    return pdPASS;
}
void ulTaskNotifyTake(int, int) {}
void xTaskNotifyGive(TaskHandle_t) {}
void vTaskDelete(void*) {}
void vTaskDelay(int) {}
#define pdMS_TO_TICKS(x) (x)
void xEventGroupClearBits(int, int mask) { bits &= ~mask; }
void xEventGroupSetBits(int, int mask) { bits |= mask; }
#define ESP_ERROR_CHECK(x) (x)
void esp_io_expander_set_level(int, int, int level) { pulses += level; }
namespace Lang::Strings {
    const char *CONNECTING="", *DETECTING_MODULE="", *SWITCH_TO_4G_NETWORK="",
               *SWITCH_TO_WIFI_NETWORK="", *VERSION="";
}
namespace Lang::Sounds { const char* OGG_SUCCESS = ""; }
namespace SystemInfo { void PrintHeapStats() {} }
struct Settings {
    Settings(std::string ns, bool) { assert(ns == "network"); }
    int GetInt(std::string key, int fallback) { return saved < 0 ? fallback : saved; }
    void SetInt(std::string key, int value) { assert(key == "type"); saved = value; }
};
struct Display {
    void ShowNotification(const char*) {}
    void SetStatus(const char*) {}
    void SetChatMessage(const char*, const char*) {}
    void UpdateStatusBar(bool) {}
    void EnableOutput(bool) { assert(false); }
    void SetBrightness(int) { assert(false); }
};
using gpio_num_t = int;
constexpr int GPIO_NUM_NC = -1;
enum class NetworkEvent { Connected, Disconnected };
enum class PowerSaveLevel { LOW_POWER };
using NetworkEventCallback = std::function<void(NetworkEvent, const std::string&)>;
struct NetworkInterface {};
struct Board {
    NetworkEventCallback emit;
    Display display;
    NetworkInterface net;
    static Board& GetInstance() { static Board b; return b; }
    Display* GetDisplay() { return &display; }
    Display* GetAudioCodec() { return &display; }
    Display* GetBacklight() { return &display; }
    virtual ~Board() = default;
    virtual void SetNetworkEventCallback(NetworkEventCallback cb) { emit = cb; }
    virtual void StartNetwork() { emit(NetworkEvent::Connected, "ready"); }
    void StopNetwork() { assert(closed == starts); emit(NetworkEvent::Disconnected, "old"); }
    virtual NetworkInterface* GetNetwork() { return &net; }
    virtual std::string GetBoardType() { return ""; }
    virtual const char* GetNetworkStateIcon() { return ""; }
    virtual void SetPowerSaveLevel(PowerSaveLevel) {}
    virtual std::string GetBoardJson() { return ""; }
    virtual std::string GetDeviceStatusJson() { return ""; }
};
struct WifiBoard : Board { void SuspendNetworkEvents() {} };
struct Ml307Board : Board { Ml307Board(int, int, int) {} };
struct Ota {
    bool HasMqttConfig() { return !websocket; }
    bool HasWebsocketConfig() { return websocket; }
    bool HasServerTime() { return false; }
    std::string GetCurrentVersion() { return ""; }
};
struct Protocol {
    bool cancelled = false;
    void CancelPendingTasks() { cancelled = true; }
    void CloseAudioChannel(bool) { assert(cancelled); ++closed; }
};
struct Audio {
    void EnableAudioTesting(bool) {}
    void EnableVoiceProcessing(bool) {}
    void EnableWakeWordDetection(bool) {}
    void ResetDecoder() {}
    void PlaySound(const char*) {}
};
struct Application {
    static Application& GetInstance() { static Application app; return app; }
    DeviceStateMachine machine;
    std::vector<Job> pending;
    std::mutex mutex_;
    std::unique_ptr<Protocol> protocol_;
    std::unique_ptr<Ota> ota_;
    Audio audio_service_;
    std::string last_error_message_;
    TaskHandle_t activation_task_handle_ = nullptr;
    int event_group_ = 0, protocol_generation_ = 0;
    bool pending_listening_start_ = false, play_popup_on_listening_ = false;
    bool reconnect_after_switch_ = false, startup_completed_ = false, use_websocket_ = false;
    bool pending_startup_wake_word_hint_ = false, has_server_time_ = false;
    DeviceState GetDeviceState() { return machine.GetState(); }
    void SetDeviceState(DeviceState state) { assert(machine.TransitionTo(state)); }
    void Schedule(Job job) { pending.push_back(job); }
    void Drain() { for (auto& job : std::exchange(pending, {})) job(); }
    void Reboot() { assert(false); }
    void StopNotification() { SetDeviceState(kDeviceStateIdle); }
    void CheckAssetsVersion() {}
    void CheckNewVersion() { ++activations; }
    void InitializeProtocol() {
        assert(!protocol_ && use_websocket_ == websocket);
        protocol_ = std::make_unique<Protocol>();
        ++starts;
    }
    bool SwitchNetwork(Job);
    void HandleNetworkConnectedEvent();
    void ActivationTask();
    void HandleActivationDoneEvent();
};
#include "dual_network_board.cc"
'''


DRIVER = r'''
struct TestBoard : DualNetworkBoard {
    TestBoard() : DualNetworkBoard(47, 48, 38, 0) {}
    bool modem_powered_ = false;
    int io_expander = 0, MOD_PWRON_EXIO = 1;
    /* POWER */
    bool Switch() { return SwitchNetworkInPlace([this] { PowerOnModem(); }); }
};
int main(int argc, char** argv) {
    websocket = std::string(argv[1]) == "websocket";
    auto& app = Application::GetInstance();
    app.SetDeviceState(kDeviceStateStarting);
    app.SetDeviceState(kDeviceStateWifiConfiguring);
    TestBoard board;
    auto* wifi = &board.GetCurrentBoard();
    Board* cell = nullptr;
    int connections = 0;
    board.SetNetworkEventCallback([&](NetworkEvent event, std::string data) {
        assert(event == NetworkEvent::Connected && data == "ready");
        ++connections;
        app.HandleNetworkConnectedEvent();
    });
    for (int i = 1; i <= 4; ++i) {
        auto& old = board.GetCurrentBoard();
        old.emit(NetworkEvent::Connected, "queued before switch");
        bits = 15;
        assert(board.Switch() && !board.Switch());
        assert(bits == 0 && app.GetDeviceState() == kDeviceStateStarting);
        std::exchange(worker, {})();
        assert(saved == i % 2 && pulses == 1 && &old != &board.GetCurrentBoard());
        if (!cell) cell = &board.GetCurrentBoard();
        assert(&board.GetCurrentBoard() == (saved ? cell : wifi));
        old.emit(NetworkEvent::Disconnected, "late");
        app.Drain();
        assert(connections == i && app.GetDeviceState() == kDeviceStateActivating);
        assert(!board.Switch());
        std::exchange(worker, {})();
        assert(bits == MAIN_EVENT_ACTIVATION_DONE);
        app.HandleActivationDoneEvent();
        app.Drain();
        assert(app.GetDeviceState() == kDeviceStateIdle && activations == 1 && starts == i);
        TestBoard restored;
        assert(restored.GetNetworkType() == board.GetNetworkType());
        fail_launch = true;
        assert(!board.Switch() && app.protocol_ && !app.protocol_->cancelled && saved == i % 2);
        fail_launch = false;
        app.SetDeviceState(i == 1 ? kDeviceStateSpeaking : kDeviceStateListening);
    }
}
'''
