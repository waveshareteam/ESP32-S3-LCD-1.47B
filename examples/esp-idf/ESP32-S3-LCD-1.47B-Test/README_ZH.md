# ESP32-S3-LCD-1.47B-Test

[English](README.md) | 简体中文

## 功能

通过 LVGL 界面查看存储容量、电池电压、QMI8658 姿态和无线扫描结果，并测试 RGB 灯及背光。

## 硬件需求

使用 ESP32-S3-LCD-1.47B 和 MicroSD 卡。测试前请备份卡内数据，挂载失败时程序可能格式化存储卡。

## 怎么运行

插入存储卡并通过 USB 连接开发板。在 ESP-IDF v6.1（6.1.0）终端中进入本目录，将 `PORT` 替换为实际串口。

```sh
idf.py set-target esp32s3
idf.py build
idf.py -p PORT flash monitor
```

## 预期现象

屏幕显示板载参数。单击或双击 BOOT 选择下一项或上一项，长按 BOOT 操作当前选中的可点击控件。

## 常见问题

若无法读取存储卡，请检查串口挂载日志和卡的连接。
