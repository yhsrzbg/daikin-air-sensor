# 大金 BRY88AB151K · ESPHome + 米家 3 Pro v19.2

适用于未加装甲醛模块的 BRY88AB151K。ESPHome 提供温湿度、CO₂、PM2.5 和 TVOC，米家通过蓝牙将设备识别为米家智能温湿度计 3 Pro。固件会根据 I²C 数据帧自动识别 PM2005 或 PM2105。

## 自编译版的米家配对开关

设备网页表格最后一行 **Mi Home – Allow Pairing** 默认开启，设置由 ESPHome 保存，重启后恢复。切换后请给设备留出约一分钟写入闪存。

- 关闭时拒绝新的米家注册，保留原有绑定、登录和读数。未绑定时暂停米家配对广播，BLE 仍然运行。网页 **Mi Home Re-pair** 和机身长按 7 秒的解绑操作均不生效。
- 重新开启允许配对，不会自动清除已有绑定。确实需要解绑时再按 **Mi Home Re-pair**。
- 通过 Home Assistant 也可操作此配置开关。它只控制米家配对，不能限制访问设备网页或 API。

以下 v19.2 下载链接指向原有预编译镜像。要使用新开关，请编译本目录的配置。

## 无线安装

[下载 v19.2 OTA 固件](../../firmware/ota/daikin-air-t3pro-v19.2-en.ota.bin) · [下载 v19.2 Factory 合并镜像（串口直刷 0x0）](../../firmware/daikin-air-t3pro-v19.2-en.factory.bin)。

- 设备已经运行 ESPHome 且网页可访问时，通过 **OTA Update** 上传 OTA 固件。
- 设备仍在运行大金原厂固件时，可按 [原厂免拆 OTA 指南](../../README-STOCK-OTA.md) 刷入 v19.2。目前已实测 3 台原厂机免拆首刷正常启动，各平台也有大量用户反馈刷机成功，目前仅 1 人提交 Issue 反馈老版原厂引导（`ESP-IDF v3.3-beta3`）刷后循环复位；如遇重启后无热点，请按文档中的[串口恢复](../../README-STOCK-OTA.md#串口恢复)步骤直接刷入 Factory 镜像救回。
- 拆机串口首刷或救砖时，可直接将 `daikin-air-t3pro-v19.2-en.factory.bin` 写入 `0x0`（含 ESP-IDF `v5.5.6` 二级引导与分区表，已实机串口验证，无需先刷旧版再二次 OTA）。

升级后在米家 App 的「添加设备」搜索米家智能温湿度计 3 Pro。需要清除设备端米家绑定时，在设备网页使用 **Mi Home Re-pair** 按钮。

## PM2.5 采样间隔

设备网页和 Home Assistant 的 **PM2.5 Sampling Interval** 滑条支持 0–60 分钟。设置即时生效，重启后恢复。

- **0** 为持续测量，ESPHome 每 15 秒读取一次。
- **1–60** 为每隔设定的分钟数启动测量。取得新的有效读数后发送停测指令，并保留最后一次读数。

从 v19 升级时，英文滑条会迁移已保存的间隔。v19.1 已在 PM2005 实机验证网页 OTA、15 分钟设置迁移、采样和停测命令应答。两种帧格式通过模拟测试，PM2105 还待实机验证。

## TVOC 采样与上报

SGP30 每秒采样一次，用于传感器内部的动态基线补偿。TVOC 的 `throttle: 15s` 限制发布间隔，正常情况下每 15 秒通过 ESPHome API 向 Home Assistant 上报一笔读数。[SGP30 数据手册](https://sensirion.com/media/documents/984E0DD5/61644B8B/Sensirion_Gas_Sensors_Datasheet_SGP30.pdf#page=9)

## 编译

保留配置文件与同目录的 `components/`。在本目录使用 ESPHome 2026.11.0 编译。

```sh
esphome compile daikin-air-sensor.yaml
```

编译生成的 `firmware.ota.bin` 是 ESPHome 网页 OTA 与原厂无线 OTA 使用的应用镜像；`firmware.factory.bin` 是包含二级引导、分区表与应用的完整串口合并镜像（写入 `0x0`）。

- **OTA 应用镜像**（`firmware/ota/daikin-air-t3pro-v19.2-en.ota.bin`）：`1,249,344` 字节，SHA-256 `a18d9c3e5592c8c6f7c59f19c4b30e7fd93b08d515cffb3c4a7b4e0093a71214`
- **Factory 合并镜像**（`firmware/daikin-air-t3pro-v19.2-en.factory.bin`）：`1,314,880` 字节，SHA-256 `382de2f30c63277622614e703986a95ad6c6fd33935b4e7a38f0b898accdfafd`
