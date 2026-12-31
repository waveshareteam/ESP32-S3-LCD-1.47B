# ESP32-S3-LCD-1.47B-Test

English | [简体中文](README_ZH.md)

## What It Does

The LVGL interface displays storage capacity, battery voltage, QMI8658 readings and wireless scan results, and demonstrates the RGB LED and backlight.

## Hardware Required

Use an ESP32-S3-LCD-1.47B and a microSD card. Back up the card first because the demo may format it if mounting fails.

## How to Run

Insert the card and connect the board via USB. In an ESP-IDF v6.1 (6.1.0) terminal, run these commands here with the actual serial port in place of `PORT`.

```sh
idf.py set-target esp32s3
idf.py build
idf.py -p PORT flash monitor
```

## Expected Result

The display shows onboard parameters. Single-click or double-click BOOT to select the next or previous item. Hold BOOT to activate the selected clickable control.

## Troubleshooting

If the card is inaccessible, check the serial mount log and card connection.
