#include "core/bus_HAL.h"
#include "core/powerSave.h"
#include <esp_sleep.h>
#include <interface.h>

/*
 * Mini Stick ESP32 — board glue for Bruce.
 * Wiring see connections.md / README.md in the project root.
 *
 *   CC1101 : SCK=18 MISO=19 MOSI=23 CS=5 GDO0=25 GDO2=26
 *   OLED   : SDA=21 SCL=22 (SSD1306 128x64, 0x3C)
 *   Buttons: PREV=32 NEXT=33 SEL=27 (active LOW, INPUT_PULLUP)
 *   IR     : TX=4 RX=13
 */

#define BTN_PREV 32
#define BTN_NEXT 33
#define BTN_SEL 27

/***************************************************************************************
** Function name: _setup_gpio()
** Location: main.cpp
** Description: initial setup for the device
***************************************************************************************/
void _setup_gpio() {
    // I2C: дисплей и шина устройств Bruce (I2C scanner, PN532 и т.д.)
    bruceConfigPins.i2c_bus = {(gpio_num_t)21, (gpio_num_t)22};  // sda, scl
    bruceConfigPins.sys_i2c = {(gpio_num_t)21, (gpio_num_t)22};  // sda, scl
    setSysI2CBus(&Wire);

    // CC1101 на general-purpose SPI (M5 RF module НЕ используется)
    bruceConfigPins.CC1101_bus = {
        (gpio_num_t)18,  // sck
        (gpio_num_t)19,  // miso
        (gpio_num_t)23,  // mosi
        (gpio_num_t)5,   // cs
        (gpio_num_t)25,  // gdo0 / io0
        (gpio_num_t)26   // gdo2 / io2 (если не выведено — поставь GPIO_NUM_NC)
    };
    bruceConfigPins.rfModule = CC1101_SPI_MODULE;

    // Общая SPI-шина (RC522 / PN532 / опциональная SD-карта)
    bruceConfigPins.outer_bus = {(gpio_num_t)18, (gpio_num_t)19, (gpio_num_t)23, (gpio_num_t)5};
    bruceConfigPins.PN532_bus = {(gpio_num_t)18, (gpio_num_t)19, (gpio_num_t)23, (gpio_num_t)15};
    bruceConfigPins.SDCARD_bus = {(gpio_num_t)18, (gpio_num_t)19, (gpio_num_t)23, (gpio_num_t)15};

    // Однопиновые RF-модули (если кто-то подключит вместо CC1101)
    bruceConfigPins.rfTx = 25;
    bruceConfigPins.rfRx = 26;

    // ИК
    bruceConfigPins.irTx = 4;
    bruceConfigPins.irRx = 13;
    bruceConfigPins.irTxRepeats = 0;

    bruceConfigPins.rotation = 0;  // OLED 128x64 уже landscape

    // UART / GPS / CH9329 — пины не подключены; назначь в Config > Set Device pins при нужде.

    pinMode(BTN_PREV, INPUT_PULLUP);
    pinMode(BTN_NEXT, INPUT_PULLUP);
    pinMode(BTN_SEL, INPUT_PULLUP);
}

/*********************************************************************
** Function: _setBrightness
** SSD1306 не имеет подсветки — яркость задаётся в его драйвере.
*********************************************************************/
void _setBrightness(uint8_t brightval) {}

/*********************************************************************
** Function: InputHandler
** PrevPress, NextPress, SelPress, EscPress, AnyKeyPress
*********************************************************************/
void InputHandler(void) {
    static unsigned long tm = 0;
    if (millis() - tm < 200 && !LongPress) return;

    bool prevPressed = (digitalRead(BTN_PREV) == LOW);
    bool nextPressed = (digitalRead(BTN_NEXT) == LOW);
    bool selPressed = (digitalRead(BTN_SEL) == LOW);

    bool anyPressed = prevPressed || nextPressed || selPressed;
    if (anyPressed) tm = millis();
    if (anyPressed && wakeUpScreen()) return;

    AnyKeyPress = anyPressed;

    // В HAS_3_BUTTONS Esc = одновременное нажатие Prev + Next
    if (prevPressed && nextPressed) {
        EscPress = true;
        return;
    }

    PrevPress = prevPressed;
    NextPress = nextPressed;
    SelPress = selPressed;
}

/*********************************************************************
** Function: powerOff
** Аппаратного управления питанием нет — просто переходим в deep sleep.
*********************************************************************/
void powerOff() { esp_deep_sleep_start(); }

/*********************************************************************
** Function: checkReboot
*********************************************************************/
void checkReboot() {}
