# baji-touch-lcd-2.1-ml307

在 `config.h` 中设置 `DEFAULT_NETWORK_TYPE` 后重新构建。设为 `0` 时首次启动使用 Wi-Fi，设为 `1` 时使用 ML307 4G（默认）。

长按 BOOT 约 2 秒可切换网络。`DualNetworkBoard` 将选择保存到 NVS 的 `network/type` 并重启。只要该值存在，设备就优先使用上次选择，即使重新刷入改过默认值的固件也一样。

ML307 的 TX、RX、DTR 按 ESP32-S3 侧命名，分别接 GPIO47、48、38。TCA9554 的 P0、P1 经 Q7、Q6 反相控制复位和开机。选择 4G 时，P1 输出 1 秒高电平开机脉冲。

## 构建

在项目根目录加载 ESP-IDF 环境后运行

```sh
python scripts/build.py baji/baji-touch-lcd-2.1-ml307 --name baji-touch-lcd-2.1-ml307 --zip
```

使用 ESP32-S3R8、8 MB Octal PSRAM 和 GD25Q256 32 MB Quad Flash。分区表为 `partitions/v2/32m.csv`，assets 分区从 0xA00000 延伸至 0x1A00000（不含）。构建配置启用 `CONFIG_BOOTLOADER_CACHE_32BIT_ADDR_QUAD_FLASH`，允许映射 16 MB 以上的地址。此项在 ESP-IDF 6.0.2 中依赖实验性功能开关。

## 接线与操作

| 功能 | 接线与行为 |
| --- | --- |
| 电源 | GPIO1 保持供电，GPIO2 接 KEY_ON。长按约 2.6 秒显示关机提示，关闭背光和电源保持并进入低功耗；再次按电源键唤醒。USB 供电时可能继续运行。 |
| BOOT | GPIO0，单击控制对话。在 Wi-Fi 启动阶段单击进入配网。 |
| I²C | SDA GPIO6，SCL GPIO7。两颗音量键依赖 TCA9554（0x20），需装 U6，R57 不装。INT 接 GPIO21。 |
| TCA9554 | P2、P3 接 KEY_1、KEY_2，低电平有效，单击音量加、减 10；长按音量+后，5 秒内再次短按确认切换网络，长按音量−静音。P5 控制功放，P6 为运行灯，P7 复位屏幕。 |
| LCD | 2.1 英寸，360 × 360，RGB565。QSPI 时钟 GPIO12，CS GPIO10，D0 至 D3 依次接 GPIO11、13、14、9。背光 PWM 用 GPIO15，TE 预留 GPIO8。 |
| 触摸 | 仅保留引脚。复用 I²C，INT 为 GPIO17，复位与 LCD 共用 P7。不初始化触摸控制器。 |
| 音频 | 按 ES8311（CE 接地，7 位地址 0x18）和模拟麦克风装配。MCLK、BCLK、WS、DOUT、DIN 依次接 GPIO45、41、46、42、40。GPIO39 预留给数字麦克风。 |

## 实机验收

检查冷启动、屏幕方向与颜色、背光、按键、录放音及功放静音。用已知内容校验 16 MB 边界以上的 Flash 映射读取。确认模组开机、SIM 注册和联网，再测试两个方向的切网、重启后的网络选择及 Wi-Fi 配网和重连。
