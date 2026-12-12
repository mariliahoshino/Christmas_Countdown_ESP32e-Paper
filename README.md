# Christmas_Countdown_ESP32e-Paper

# 🎄 Christmas & New Year Countdown — ESP32-S3 e-Paper

<img src = "https://github.com/mariliahoshino/Christmas_Countdown_ESP32e-Paper/blob/main/images/Project_Countdown_ESP32S3ePaper_001.jpg?raw=true"  height="400" widht="600">

An ultra-low-power, battery-operated countdown display built for the **Waveshare ESP32-S3-ePaper-1.54 / ESP32-S3-Touch-ePaper-1.54** development board. It connects to Wi-Fi briefly to synchronize the current date via NTP, calculates the remaining days until **Christmas** (automatically switching to **New Year's Day** after December 25), updates the e-Paper display, and enters **Deep Sleep** until the next midnight (`00:00:10`).

---

## ✨ Features

- **Automatic NTP Time Synchronization:** Connects to Wi-Fi on wake-up (`pool.ntp.org` / `time.nist.gov`) to fetch accurate date and time, then immediately powers off the Wi-Fi radio to conserve battery.
- **Smart Target Switching:** Counts down to **Christmas (Dec 25)** and automatically switches the target to **New Year's Day (Jan 1)** once Christmas passes.
- **Dynamic Midnight Deep Sleep:** Calculates the exact number of seconds remaining until `00:00:10` of the next day, waking up only once every 24 hours to prevent clock drift and maximize battery life.
- **Battery Latch & Real-Time Voltage Monitoring:**
  - Keeps the internal LiPo battery power rail latched during Deep Sleep via `GPIO 17` (`gpio_hold_en`).
  - Displays real-time battery voltage (`BAT:X.XXV`) in the top-right corner of the screen.
  - Displays a **"BATERIA FRACA"** (Low Battery) warning at the bottom of the screen whenever voltage drops below `3.55V`.

---

## 🛠️ Hardware & Pinout

- **Board:** Waveshare ESP32-S3-Touch-ePaper-1.54 (V1 & V2 revisions)
- **MCU:** `ESP32-S3-PICO-1-N8R8` (V2: 8MB Flash, 8MB OPI PSRAM) / `ESP32-S3FH4R2` (V1: 4MB Flash, 2MB QSPI PSRAM)
- **Display:** 1.54-inch Black & White e-Paper (`200 × 200` resolution, `GxEPD2_154_D67` / `GDEH0154D67` driver)
- **Battery Sense:** `1:2` resistor voltage divider (`200kΩ` + `200kΩ`) connected to `GPIO 4`

### 📌 Pinout Mapping

| Function | ESP32-S3 Pin | Description |
| :--- | :---: | :--- |
| **EPD_CS** | `GPIO 11` | e-Paper SPI Chip Select |
| **EPD_DC** | `GPIO 10` | e-Paper Data / Command |
| **EPD_RST** | `GPIO 9` | e-Paper Reset |
| **EPD_BUSY** | `GPIO 8` | e-Paper Busy Status |
| **EPD_SCLK** | `GPIO 12` | e-Paper SPI Clock |
| **EPD_MOSI** | `GPIO 13` | e-Paper SPI Data (SDI) |
| **EPD_PWR** | `GPIO 6` | e-Paper 3.3V Power Enable (**Active `LOW`**) |
| **BAT_PWR_EN** | `GPIO 17` | Battery MOSFET Latch (`HIGH` + `gpio_hold_en` in Deep Sleep) |
| **BUT_PWR_EN** | `GPIO 18` | Power Button Sense (`BAT_KEY`) |
| **BAT_ADC_PIN** | `GPIO 4` | Analog Battery Voltage Reading (`BAT_ADC`) |

---

## ⚙️ Arduino IDE Configuration

Before compiling `ESP32_EpaperWS.ino`, configure the **Tools** menu in Arduino IDE according to your board revision (see `Tools Configuration.png`):

| Setting | V1 Board (`ESP32-S3FH4R2`) | V2 Board (`ESP32-S3-PICO-1-N8R8`) |
| :--- | :--- | :--- |
| **Board** | `ESP32S3 Dev Module` | `ESP32S3 Dev Module` |
| **USB CDC On Boot** | `Enabled` | `Enabled` |
| **CPU Frequency** | `240MHz (WiFi)` | `240MHz (WiFi)` |
| **Flash Mode** | `QIO 80MHz` | `QIO 80MHz` |
| **Flash Size** | `4MB (32Mb)` | `4MB (32Mb)` *(or `8MB (64Mb)`)* |
| **Partition Scheme** | `Huge APP (3MB No OTA/1MB SPIFFS)` | `Huge APP (3MB No OTA/1MB SPIFFS)` |
| **PSRAM** | `QSPI PSRAM` | **`OPI PSRAM`** |

> **⚠️ Critical Hardware Notes:**
> 1. **Display Power (`GPIO 6`):** Must be set to **`LOW`** (`digitalWrite(EPD_PWR, LOW)`) to enable the e-Paper power rail.
> 2. **Battery Deep Sleep Hold (`GPIO 17`):** When running solely on the internal battery, `gpio_hold_en((gpio_num_t)17)` and `gpio_deep_sleep_hold_en()` **must** be executed before `esp_deep_sleep_start()`. Without this, the board cuts off battery power completely upon entering sleep and will not wake up at midnight.

---

## 🚀 Getting Started

1. **Install Required Libraries** in the Arduino Library Manager:
   - [GxEPD2](https://github.com) by Jean-Marc Zingg
   - **Adafruit GFX Library**
2. **Configure Wi-Fi & Timezone:**
   Open `ESP32countdown/ESP32_EpaperWS.ino` and update your Wi-Fi credentials and UTC offset:
   ```cpp
   const char* ssid     = "Wifi";
   const char* password = "Password";
   const long  gmtOffset_sec = -10800; // UTC-3 (Brasília)
   ```
3. **Upload & Run on Battery:**
   - Connect the board via USB-C and upload the sketch.
   - Unplug the USB cable and press/hold the side **PWR** button for ~1–2 seconds until the display begins refreshing.
   - The screen will update with the current countdown and battery voltage, then sleep until `00:00:10` every night.

---

## 📚 References & Documentation

- **GxEPD2 Library:** [https://github.com](https://github.com)
- **Waveshare Official Wiki:** [https://waveshare.com](https://waveshare.com)
- **Waveshare Official Examples:** [https://github.com](https://github.com)

---

## 📂 Repository Structure

- `ESP32countdown/ESP32_EpaperWS.ino` — Main Arduino sketch.
- `ESP32countdown/Tools Configuration.png` — Arduino IDE board configuration reference for V1 and V2.
- `ESP32-S3-Touch-ePaper-1.54-Schematic.pdf` — Official V2 hardware schematic.

---

## 📄 License

This project is licensed under the **GPL-3.0 License** — see the [LICENSE](LICENSE) file for details.
