# LCD_Image

[English](README.md) | 简体中文

## 功能

从 MicroSD 卡根目录读取 PNG 图片，按文件名自然排序轮播。解码使用内置的 LodePNG，不依赖 LVGL。

## 硬件需求

使用 ESP32-S3-LCD-1.47B 和 FAT32 格式的 MicroSD 卡。将[示例图片](../../arduino/examples/LCD_Image/SD%20Card%20File/)或自己的 PNG 文件直接复制到卡的根目录。

## 怎么运行

插入存储卡并通过 USB 连接开发板。在 ESP-IDF v6.1（6.1.0）终端中进入本目录，将 `PORT` 替换为实际串口。

```sh
idf.py set-target esp32s3
idf.py build
idf.py -p PORT flash monitor
```

## 预期现象

多张图片默认每 2 秒切换一次，单张图片持续显示。小图居中，大图等比例缩小，透明区域显示为黑色。

## 常见问题

黑屏时检查串口日志、卡的挂载状态和文件扩展名。建议使用 172 × 320 像素的 PNG 图片，更换图片后按 RESET 重新扫描。
