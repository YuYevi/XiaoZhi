# baji-touch-lcd-2.1-ml307

BAJI 2.1 英寸 360×360 ST77916 触摸屏的 Wi-Fi + ML307 双网络版本。未保存网络选择时默认 Wi-Fi，已保存的选择优先。

```sh
python scripts/build.py baji/baji-touch-lcd-2.1-ml307 --name baji-touch-lcd-2.1-ml307
```

BOOT 仅用于硬件下载模式，不注册固件按键事件。对话、音量、配网和切网由以下三个操作按键控制。

| 操作按键 | 功能 |
| --- | --- |
| KEY_1 单击 | 音量减 10%，最低 0% |
| KEY_1 双击 | 启动或配网阶段切换 Wi-Fi/ML307，保存选择后重启生效 |
| KEY_2 单击 | 音量加 10%，最高 100% |
| KEY_2 长按 2 秒 | Wi-Fi 模式下进入 BluFi 蓝牙配网 |
| KEY_ON 单击 | 控制对话 |
| KEY_ON 长按 3 秒后松开 | 关机，再按可开机 |

运行中的双击不触发网络切换。ML307 模式下长按 KEY_2 会提示先切换到 Wi-Fi。

仅在选择 ML307 时执行模组开机流程。硬件接线、32MB 分区、触摸控制器、TE 同步与验收要求见 [BAJI 公共说明](../README.md)。
