# Mini Stick ESP32 — аналог M5 Stick под Bruce

> **Состав репозитория:** `bruce-board/` — конфиг кастомного борда `mini-stick-esp32`,
> `firmware/` — готовый слитый образ Bruce, `smoke_test/` — проверка распиновки,
> `flash.bat` — прошивка одной командой. Корпус лежит в отдельном репозитории
> `mini-stick-case`.
>
> ⚠️ Прошивка Bruce предназначена **только для авторизованного тестирования**
> собственного оборудования.

Самодельный «стик» на ESP32-WROOM-32 с:

- **CC1101** (Sub-GHz 315/433/868/915 МГц, антенна),
- **OLED 0.96" 128×64 I²C** (SSD1306 / SH1106, белые пиксели),
- **ESP32-WROOM-32 + CH340, Type-C** (Wi‑Fi + BT).

Цель — получить портативный device под прошивку **Bruce** с отдельными кнопками и суб‑ГГц.

> ⚠️ Важно: официальный web-флашер и готовые `Bruce-M5Stick*.bin` рассчитаны на другие дисплеи (TFT/ST7789). Твой OLED SSD1306 I²C работает в Bruce только через бэкенд **LovyanGFX**, поэтому нужно собрать свой образ с файлами из папки [`bruce-board/`](bruce-board/).

---

## 1. Распиновка

| ESP32-WROOM-32 | Модуль | Контакт модуля | Примечание |
|---|---|---|---|
| **GPIO18** | CC1101 | `SCLK / SCK` | VSPI |
| **GPIO19** | CC1101 | `MISO` | |
| **GPIO23** | CC1101 | `MOSI` | |
| **GPIO5** | CC1101 | `CSN / CS` | |
| **GPIO25** | CC1101 | `GDO0` | основной RF‑пин |
| **GPIO26** | CC1101 | `GDO2` | если на модуле не выведен — оставь NC |
| **GPIO21** | OLED | `SDA` | I²C0 |
| **GPIO22** | OLED | `SCL` | I²C0 |
| **GPIO32** | Кнопка | `PREV / UP` | кнопка на GND, `INPUT_PULLUP` |
| **GPIO33** | Кнопка | `NEXT / DOWN` | кнопка на GND, `INPUT_PULLUP` |
| **GPIO27** | Кнопка | `SEL / OK` | кнопка на GND, `INPUT_PULLUP` |
| GPIO4 | ИК | `IR TX` | ИК‑LED через 100 Ом |
| GPIO13 | ИК | `IR RX` | VS1838B / TSOP38238 |
| GPIO34 | Батарея (опция) | делитель 2:1 | ADC, только input |
| **3V3** | CC1101 + OLED | `VCC` | только 3.3 В! |
| **GND** | все модули | `GND` | общая земля |

Схема (упрощённо):

```
                    ESP32-WROOM-32
             ┌────────────────────────┐
  CC1101 SCLK├─18              GPIO21├─ OLED SDA
  CC1101 MISO├─19              GPIO22├─ OLED SCL
  CC1101 MOSI├─23              GPIO32├─ BTN «Назад» ── GND
  CC1101 CSN ├─5               GPIO33├─ BTN «Вперёд» ── GND
  CC1101 GDO0├─25              GPIO27├─ BTN «OK» ────── GND
  CC1101 GDO2├─26              GPIO4 ├─ ИК LED → 100 Ом
             │                 GPIO13├─ ИК приёмник
             │                 GPIO34├─ BAT ADC (опция)
             │                   3V3 ├─ VCC CC1101 + OLED
             │                   GND ├─ GND всех модулей
             └────────────────────────┘
```

Подробности и варианты — в [`bruce-board/connections.md`](bruce-board/connections.md).

---

## 2. Железные подводные камни

1. **CC1101 — только 3.3 В.** Подача 5 В убивает чип. Общий GND обязателен.
2. **Антенна.** Для 433.92 МГц — провод **~17.3 см** (четверть волны). Без антенны не передавай — можно сжечь PA.
3. **Адрес OLED.** Обычно `0x3C`, иногда `0x3D`. Если экран пустой — запусти smoke-test, он покажет адрес, и поправь `-DTFT_ADDR` в `.ini`.
4. **CH340 ≠ USB ESP32.** У WROOM‑32 нет native USB, поэтому BadUSB/HID через Type‑C не работает. CH340 — только UART. Для BadUSB нужен отдельный CH9329 (в Bruce есть `badusb_bus`) или плата на ESP32‑S3.
5. **Не трогай GPIO0/2/12/15 на старте** — это strapping-пины. GPIO16/17 не используй, если на модуле стоит PSRAM.
6. **Кнопки** подключены к GND, в коде включён `INPUT_PULLUP`. Экран 128×64 монохромный — меню Bruce будет тесным (≈4 строки), но рабочим.

---

## 3. Прошивка Bruce

### 3.1. Подготовка

```powershell
# PlatformIO (через VS Code extension или CLI)
pip install platformio
git clone --recurse-submodules https://github.com/BruceDevices/firmware.git Bruce
```

### 3.2. Добавляем свой борд

Скопируй содержимое [`bruce-board/`](bruce-board/) в `Bruce/boards/mini-stick-esp32/`:

```
Bruce/boards/mini-stick-esp32/
├── mini-stick-esp32.ini
├── interface.cpp
└── connections.md
```

`platformio.ini` в Bruce автоматически подхватывает `boards/*/*.ini`, дополнительно ничего править не надо.

### 3.3. Сборка и прошивка

```powershell
cd Bruce
pio run -e mini-stick-esp32

# порт посмотреть через: pio device list
pio run -e mini-stick-esp32 -t upload --upload-port COM3
```

Если порт не находится — установи драйвер CH340 и/или удерживай кнопку **BOOT (GPIO0 → GND)** во время подключения.

Альтернатива через esptool (файлы из `.pio/build/mini-stick-esp32/`):

Готовый слитый образ уже лежит в [`firmware/Bruce-mini-stick-esp32.bin`](firmware/Bruce-mini-stick-esp32.bin) — его можно залить сразу, без сборки:

```powershell
python -m esptool --chip esp32 --port COM3 --baud 921600 write_flash 0x0 firmware\Bruce-mini-stick-esp32.bin
```

### 3.4. Первый запуск

В меню Bruce зайди в **Config → Set Device pins** и проверь:

- CC1101: `SCK 18, MISO 19, MOSI 23, CS 5, GDO0 25, GDO2 26`
- RF module: **CC1101 (SPI)**
- I²C bus: `SDA 21, SCL 22`
- IR TX/RX: `4 / 13`
- частота RF: `433.92 MHz`

Пины кнопок заданы в `interface.cpp` (не меняются через меню).

### 3.5. Прошивка одним батником

Из корня проекта:

```powershell
flash.bat bin COM3         :: залить готовый образ из firmware\ (быстрее всего)
flash.bat COM3             :: собрать из исходников и залить Bruce
flash.bat smoke COM3       :: залить тест распиновки
flash.bat                  :: интерактивный выбор COM-порта
```

`flash.bat COM3` сам скопирует файлы из `bruce-board/` в
`Bruce/boards/mini-stick-esp32/` и запустит `pio run -t upload`. Репозиторий Bruce
должен лежать рядом (`Bruce\` или `..\Bruce\`) — иначе скрипт спросит путь.
Для режима `bin` репозиторий не нужен, только `esptool` (`pip install esptool`).

Конфиг **проверен сборкой**: `pio run -e mini-stick-esp32` завершился успешно,
образ `Bruce-mini-stick-esp32.bin` создан (Flash ~93%, RAM ~31%).

---

## 4. Проверка пайки до прошивки Bruce

В папке [`smoke_test/`](smoke_test/) лежит маленький проект: сканирует I²C, рисует текст на OLED и читает регистр VERSION у CC1101 (должен быть `0x14`).

```powershell
cd smoke_test
pio run -t upload --upload-port COM3
pio device monitor
```

Если видишь `CC1101 OK (0x14)` и текст на экране — железо собрано верно, можно ставить Bruce.

То же самое через батник: `flash.bat smoke COM3`.

---

## 5. Корпус в Blender

Папка [`case/`](case/) содержит готовую модель и параметрический скрипт:

- `case_bottom.stl` / `case_top.stl` — две части для печати (58×95×24 мм);
- `mini_stick_case.blend` — сцена с **мокапами компонентов внутри**: ESP32 52×28
  на стойках под M3 (отверстия 3 мм), CC1101 28×15 на полке с направляющими,
  OLED 25.6×26.2×3 на рёбрах, три кнопки **6×6 мм** в отверстиях 6.4 мм,
  ИК и выход под SMA; батарейного отсека нет — питание от повербанка;
- `internal_layout.png` — вид сверху внутри, `exploded_view.png` — разобранный вид;
- `make_case.py` — генератор, все размеры в блоке `CONFIG` (мм).

Открой `case/mini_stick_case.blend` через `File → Open...`, чтобы увидеть, куда
именно кладётся каждая плата. Подробная раскладка с координатами и порядок
сборки — в [`case/README.md`](case/README.md).

Если пришлёшь точные габариты своей платы ESP32 с Type‑C, OLED-модуля и тип
антенного разъёма (провод vs SMA) — подгоню параметры и добавлю отсек под
батарею.

---

## 6. Legal / безопасность

Bruce — инструмент для **авторизованного** тестирования безопасности. Используй его только со своими устройствами или с письменного разрешения владельца. Передача на Sub‑GHz также регулируется правилами использования радиочастот в твоей стране.
