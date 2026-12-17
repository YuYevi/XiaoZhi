# BAJI 2.1 英寸触摸屏板卡

两个独立固件分别为 `baji-touch-lcd-2.1-wifi` 和 `baji-touch-lcd-2.1-ml307`，目标芯片均为 ESP32-S3R8。制造商为 `baji`，板卡 type 与固件 name 各自唯一，不能混用 OTA 固件。

基于微雪 ESP32-S3-Touch-LCD-1.85C 复用 ST77916 QSPI、低速读屏 ID、16 位 RGB565、背光与 LVGL 流程，使用 BAJI 面板专用初始化序列。实际接线以项目 `docs/BAJI原理图.pdf`（AI Robot_4G_V1.5）及 `docs/BAJI网表.tel` 为准。微雪原板的代码和引脚不作修改。

实现沿用参考板卡的 `CustomBoard` 单类结构，以及 `InitializeI2c()`、`InitializeTca9554()`、`InitializeSpi()`、`Initializest77916Display()`、`InitializeButtons()` 五个初始化入口。`config.h` 保留 `BOOT_BUTTON_GPIO`、`AUDIO_*`、`I2C_*`、`DISPLAY_*`、`QSPI_*`、`TP_*` 的命名。触摸和 TE 直接添加到板卡类内，不增加硬件或音频封装类。

必要差异是实际引脚、ES8311 单编解码器音频路径、电源保持、2.1 英寸触摸与 TE，以及 ML307 版的双网络切换。扩展 IO 在编解码器初始化后使能功放；屏幕低速读取接口在切换高速接口前释放。

## 硬件

| 功能 | BAJI 引脚或接线 |
| --- | --- |
| 电源保持 PWR_CTRL | GPIO1，高电平保持供电 |
| BOOT 下载按键 | GPIO0，低电平有效，仅用于硬件下载模式 |
| KEY_1 / KEY_2 | TCA9554 P2 / P3，低电平有效 |
| KEY_ON | GPIO2，低电平有效 |
| 共用 I2C SDA / SCL | GPIO6 / GPIO7 |
| ST77916 QSPI CLK / CS | GPIO12 / GPIO10 |
| QSPI D0 / D1 / D2 / D3 | GPIO11 / GPIO13 / GPIO14 / GPIO9 |
| LCD TE / 背光 PWM | GPIO8 / GPIO15 |
| 触摸中断 | GPIO17 |
| TCA9554 | 0x20，P7 共用屏幕/触摸复位，P5 功放使能 |
| ES8311 | I2C 7 位地址 0x18，使用模拟麦克风 MIC1 |
| I2S MCLK / BCLK / WS | GPIO45 / GPIO41 / GPIO46 |
| I2S 输出 / ES8311 输入 | GPIO42 / GPIO40 |
| ML307 UART TX / RX / DTR | GPIO47 / GPIO48 / GPIO38，仅 ML307 版启用 |
| ML307 复位 / 开机控制 | TCA9554 P0 / P1，经 Q7 / Q6 反相驱动 |

两版均要求焊接 TCA9554。遵循原理图，R57 保持不焊，不能把 GPIO21 当作另一套屏幕复位输出。当前音频适配 ES8311 模拟麦克风路径，采集/播放均为 24kHz、单通道，不配置 ES7210 或设备端 AEC。数字麦克风 U8 是原理图的替代装配方案，需单独适配采集格式后使用。

Flash 为 GD25Q256（32MB），PSRAM 为 S3R8 的八线 8MB。沿用项目 `sdkconfig.defaults.esp32s3` 的 QIO、32MB Flash、`partitions/v2/32m.csv`、八线 80MHz PSRAM、BluFi 配网和 16KB 主任务栈。配置保存在源码默认项中，构建时生成的 `sdkconfig` 不作为板卡定义。

## 屏幕、触摸与 TE

屏幕为 2.1 英寸、360×360，固定使用 BAJI 面板的完整 61 条初始化指令。通过 `0x03` 读取寄存器 `0x04` 的 3 字节数据仅用于诊断，不改变初始化序列；切换 3MHz 读 ID 到 40MHz 绘图前先释放低速 IO。

触摸与其他外设共用 I2C 总线。原理图仅标注 FPC 触摸信号，没有控制器型号；当前自动检测 CST816S/CST820 兼容协议（0x15）和 CST9217（0x5a），坐标按 360×360 注册到 LVGL。若实际屏幕采用其他触摸控制器，需补充对应驱动；未检测到触摸时日志会提示，显示和语音仍可使用。屏幕和触摸使用各自 `config.h` 中同一组镜像与交换轴设置。

通过 ST77916 的 0x35 命令开启垂直消隐 TE，GPIO8 上升沿中断通知 LVGL。每个刷新周期只在第一块像素传输前等待一次，超时 25ms 后继续刷新。等待发生在显示任务，不阻塞音频任务。此机制支持 TE 同步；是否完全无撕裂还需实测屏幕扫描频率、TE 极性及整帧传输时间。

## 构建与操作

使用 ESP-IDF release/v6.1 或兼容的 6.0.1 及以上版本，不能使用 IDF 5.x。

```sh
python scripts/build.py --list-boards
python scripts/build.py baji/baji-touch-lcd-2.1-wifi --name baji-touch-lcd-2.1-wifi
python scripts/build.py baji/baji-touch-lcd-2.1-ml307 --name baji-touch-lcd-2.1-ml307
```

首次配置 ESP32-S3 时默认选中 BAJI 2.1 ML307 + Wi-Fi 板卡，纯 Wi-Fi 版位于板卡菜单的下一项，可按硬件版本切换。已有配置中保存的板卡选择优先；构建脚本按指定的板卡和变体选择，不受菜单默认值影响。两版默认蓝牙配网，BOOT 仅用于硬件下载模式，不注册固件按键事件。

`sdkconfig.defaults.esp32s3` 同时列出两款板卡的默认配置。双网络版默认启用，纯 Wi-Fi 版默认关闭，两者不能同时启用；修改源码默认板卡时将两项的 `y`/`n` 对调：

```ini
CONFIG_BOARD_TYPE_BAJI_TOUCH_LCD_2_1_ML307=y
CONFIG_BOARD_TYPE_BAJI_TOUCH_LCD_2_1_WIFI=n
```

Wi-Fi 版继承 `WifiBoard`。ML307 版继承 `DualNetworkBoard`，未保存网络选择时默认 Wi-Fi，仅在选择 ML307 时执行模组开机流程。对话、音量、配网和切网均由三个操作按键控制。

| 操作按键 | 两版共同功能 | ML307 版附加功能 |
| --- | --- | --- |
| KEY_1 | 单击减音量 10%，最低 0% | 启动或配网阶段双击切换 Wi-Fi/ML307 |
| KEY_2 | 单击加音量 10%，最高 100%；长按 2 秒进入蓝牙配网 | 配网仅在 Wi-Fi 模式生效 |
| KEY_ON | 单击控制对话；长按 3 秒后松开关机，再按开机 | 同左 |

按键采样和消抖在板卡独立任务中执行，扩展输入读取超时为 20ms，失败后退避 500ms，并取消未完成的点击或长按。启动时已按住的按键先等待松开，避免开机手势误触发操作；主任务队列最多保留一个普通按键操作。音量调整会保存设置。

关机先提示松开按键，确认松开后关闭功放、背光并释放电源保持。外部供电使设备无法完全断电时进入深度睡眠，通过 KEY_ON 唤醒。电池开机和外部供电唤醒均需实物验证。

沿用 NVS `network/type`（0 为 Wi-Fi、1 为 ML307），已有选择优先，重启保留选择。网络偏好保存和应用操作由主任务处理，切换通知通过定时器延后重启；重复请求只执行一次。运行中的双击不会触发网络切换。

切换为 32MB 分区布局首次烧录应使用完整固件及配套分区表；现有 16MB 分区布局不能直接仅 OTA 应用。已有 NVS 网络偏好仍会保留。

## 实物验收

构建成功不能代替硬件验证。应逐项检查电池供电保持、三个操作按键的单击/双击/长按、音量上下限与重启恢复、开机长按抑制、电池关机/开机和外部供电睡眠/唤醒、LCD 复位/颜色/方向/亮度、触摸边缘坐标、TE 脉冲与持续动画、麦克风采集与扬声器播放、唤醒/打断/重连、BluFi 配网，以及 ML307 冷启动/热重启/无 SIM/注册失败和双网络切换后的 NVS 恢复。实际 LCD/触摸模组型号、TE 时序与 ML307 开机脉宽仍以实物和模组规格书为准。
