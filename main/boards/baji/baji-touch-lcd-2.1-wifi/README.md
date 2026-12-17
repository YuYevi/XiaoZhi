# baji-touch-lcd-2.1-wifi

BAJI 2.1 英寸 360×360 ST77916 触摸屏的纯 Wi-Fi 版本，默认 BluFi 蓝牙配网，不启动 ML307。

```sh
python scripts/build.py baji/baji-touch-lcd-2.1-wifi --name baji-touch-lcd-2.1-wifi
```

BOOT 仅用于硬件下载模式，不注册固件按键事件。对话、音量和配网由以下三个操作按键控制。

| 操作按键 | 功能 |
| --- | --- |
| KEY_1 单击 | 音量减 10%，最低 0% |
| KEY_2 单击 | 音量加 10%，最高 100% |
| KEY_2 长按 2 秒 | 进入 BluFi 蓝牙配网 |
| KEY_ON 单击 | 控制对话 |
| KEY_ON 长按 3 秒后松开 | 关机，再按可开机 |

KEY_1 双击不执行网络切换。硬件接线、32MB 分区、触摸控制器、TE 同步与验收要求见 [BAJI 公共说明](../README.md)。
