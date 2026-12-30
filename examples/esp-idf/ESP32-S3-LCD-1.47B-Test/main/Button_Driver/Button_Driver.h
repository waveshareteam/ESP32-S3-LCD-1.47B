#ifndef BUTTON_BSP_H
#define BUTTON_BSP_H
#include <stdio.h>
#include <stdbool.h>
#include "multi_button.h"


#define BOOT_KEY_PIN     0

#define Button_PIN1   BOOT_KEY_PIN

PressEvent button_take_event(void);
void button_Init(void);

#endif
