/*
 * Smoke test для Mini Stick ESP32.
 * 1) Сканирует I2C (адрес OLED обычно 0x3C)
 * 2) Рисует текст на SSD1306 128x64
 * 3) Читает регистр VERSION у CC1101 (ожидается 0x14)
 */

#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define OLED_SDA 21
#define OLED_SCL 22
#define OLED_ADDR 0x3C

#define CC1101_SCK 18
#define CC1101_MISO 19
#define CC1101_MOSI 23
#define CC1101_CS 5

#define LED_PIN 2

Adafruit_SSD1306 display(128, 64, &Wire, -1);

static uint8_t cc1101ReadRegister(uint8_t addr) {
    digitalWrite(CC1101_CS, LOW);
    SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0));
    SPI.transfer(0x80 | addr);  // read bit + адрес
    uint8_t value = SPI.transfer(0x00);
    SPI.endTransaction();
    digitalWrite(CC1101_CS, HIGH);
    return value;
}

void setup() {
    Serial.begin(115200);
    delay(200);
    Serial.println("\n=== Mini Stick ESP32 smoke test ===");

    pinMode(LED_PIN, OUTPUT);
    pinMode(CC1101_CS, OUTPUT);
    digitalWrite(CC1101_CS, HIGH);

    Wire.begin(OLED_SDA, OLED_SCL);

    Serial.println("I2C scan:");
    for (uint8_t addr = 0x08; addr <= 0x77; addr++) {
        Wire.beginTransmission(addr);
        if (Wire.endTransmission() == 0) {
            Serial.printf("  found 0x%02X\n", addr);
        }
    }

    bool oledOk = display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);
    Serial.printf("OLED: %s\n", oledOk ? "OK" : "FAIL");

    SPI.begin(CC1101_SCK, CC1101_MISO, CC1101_MOSI, CC1101_CS);
    delay(10);
    uint8_t version = cc1101ReadRegister(0x30);  // VERSION
    Serial.printf("CC1101 VERSION: 0x%02X -> %s\n", version,
                  (version == 0x14) ? "OK" : "FAIL (проверь SPI/питание)");

    if (oledOk) {
        display.clearDisplay();
        display.setTextColor(SSD1306_WHITE);
        display.setTextSize(1);
        display.setCursor(0, 0);
        display.println(F("Mini Stick ESP32"));
        display.println(F("I2C  : 21/22"));
        display.print(F("OLED : "));
        display.println(oledOk ? F("OK") : F("FAIL"));
        display.print(F("CC1101: "));
        if (version == 0x14) {
            display.println(F("OK 0x14"));
        } else {
            display.print(F("FAIL 0x"));
            display.println(version, HEX);
        }
        display.println(F("Bruce ready!"));
        display.display();
    }
}

void loop() {
    digitalWrite(LED_PIN, !digitalRead(LED_PIN));
    delay(500);
}
