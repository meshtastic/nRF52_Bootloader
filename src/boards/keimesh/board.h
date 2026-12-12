/*
 * The MIT License (MIT)
 *
 * Copyright (c) 2020 Nick Winans
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 */

/*
 * KeiMesh kit: a ProMicro NRF52840 with a buzzer on P1.00.
 *
 * Based on promicro_nrf52840, which reads its DFU buttons on P1.00, where
 * the KeiMesh buzzer sits. Here the buttons are on P0.08, an unconnected
 * pad (pin 3 of the ProMicro footprint, next to GND on pin 4): shorting
 * pins 3 and 4 through a reset or power-up enters BLE OTA DFU.
 *
 * Pins follow the KeiMesh Meshtastic variant (variants/nrf52840/diy/keimesh).
 */

#ifndef _KEIMESH_H
#define _KEIMESH_H

#define _PINNUM(port, pin)    ((port)*32 + (pin))

#define UICR_REGOUT0_VALUE UICR_REGOUT0_VOUT_3V3

/*------------------------------------------------------------------*/
/* LED
 *------------------------------------------------------------------*/
#define LEDS_NUMBER       1
#define LED_PRIMARY_PIN   _PINNUM(0, 15) // Blue
#define LED_STATE_ON      1

/*------------------------------------------------------------------*/
/* BUTTON
 *
 * P1.00 is the buzzer, so the buttons are on P0.08. Both are the same pin:
 * shorting it to GND at boot reads as DFU + FRESET pressed, which selects
 * BLE OTA DFU.
 *------------------------------------------------------------------*/
#define BUTTONS_NUMBER    2
#define BUTTON_1          _PINNUM(0, 8)
#define BUTTON_2          _PINNUM(0, 8)
#define BUTTON_PULL       NRF_GPIO_PIN_PULLUP

/*------------------------------------------------------------------*/
/* DISPLAY - SSD1306 OLED
 *------------------------------------------------------------------*/
#define DISPLAY_CONTROLLER_SSD1306
#define DISPLAY_I2C_ADDR      0x3C

#define DISPLAY_PIN_SDA       _PINNUM(1, 4)
#define DISPLAY_PIN_SCL       _PINNUM(0, 11)

// The ProMicro's switched VCC pin (P0.13, 3V3_EN) feeds the OLED and the I2C
// pull-ups, off out of reset.
#define DISPLAY_VSENSOR_PIN   _PINNUM(0, 13)
#define DISPLAY_VSENSOR_ON    1

#define DISPLAY_WIDTH         128
#define DISPLAY_HEIGHT        64

// The KeiMesh panel reads upside down in the default orientation.
#define DISPLAY_ROTATE_180

#define DISPLAY_TITLE         "KeiMesh"

//--------------------------------------------------------------------+
// BLE OTA
//--------------------------------------------------------------------+
#define BLEDIS_MANUFACTURER  "KeiMesh"
#define BLEDIS_MODEL         "KeiMesh"

//--------------------------------------------------------------------+
// USB
//
// Same VID/PID as promicro_nrf52840, so either board's update UF2 installs
// over the other's bootloader.
//--------------------------------------------------------------------+
#define USB_DESC_VID           0x239A
#define USB_DESC_UF2_PID       0x00B3
#define USB_DESC_CDC_ONLY_PID  0x00B3

#define UF2_PRODUCT_NAME  "KeiMesh"
#define UF2_VOLUME_LABEL  "KEIMESH"
#define UF2_BOARD_ID      "nRF52840-KeiMesh"
#define UF2_INDEX_URL     "https://github.com/valzzu/meshtastic-pcbs/tree/main/KeiMesh"

#endif // _KEIMESH_H
