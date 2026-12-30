# LCD_Image

English | [简体中文](README_ZH.md)

## What It Does

Displays PNG files from the root of the microSD card in natural filename order using the bundled LodePNG decoder.

## Hardware Required

Use an ESP32-S3-LCD-1.47B and a FAT32 microSD card. Copy the [sample images](../../arduino/examples/LCD_Image/SD%20Card%20File/) or your own PNG files directly to the card root.

## How to Run

Insert the card and connect the board via USB. In an ESP-IDF v6.1 (6.1.0) terminal, run these commands here with the actual serial port in place of `PORT`.

```sh
idf.py set-target esp32s3
idf.py build
idf.py -p PORT flash monitor
```

## Expected Result

Multiple images cycle every 2 seconds by default. A single image stays on screen. Small images are centered, large images are scaled down, and transparent areas appear black.

## Troubleshooting

For a blank screen, check the serial log, card mount status and file extension. Use 172 × 320 PNG images and press RESET to rescan after changing files.
