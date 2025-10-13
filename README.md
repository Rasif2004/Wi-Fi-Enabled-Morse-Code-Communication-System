# Morse Code Project Readme

# 📡 ESP32 Morse Web Portal

An ESP32 project that turns your board into a **WiFi Access Point** with a built‑in web portal.

From the portal, you can type any text, and the ESP32 will:

- 🔊 Play the message in **Morse code** using a buzzer
- 💡 Blink the onboard/external LED in sync
- 📟 Show the message and status on a 16x2 I²C LCD (with scrolling text)

---

## ✨ Features

- Web interface served directly from the ESP32 (no internet required)
- Adjustable Morse speed (ms per unit)
- LCD feedback:
    - Idle screen shows unit timing and readiness
    - During playback, top line shows current character, bottom line scrolls the message
- Supports letters, digits, and common punctuation in Morse
- Works with Arduino core for ESP32 v3.x

---

## 🛠 Hardware Required

- ESP32 development board
- Active buzzer (connected to GPIO **5**)
- LED + resistor (or use onboard LED on GPIO **2**)
- I²C 16x2 LCD (address `0x27`)
- USB cable for programming

---

## ⚡ Wiring

| Component | ESP32 Pin |
| --- | --- |
| Buzzer + | GPIO 5 |
| LED | GPIO 2 |
| LCD SDA | GPIO 21 |
| LCD SCL | GPIO 22 |
| GND/VCC | GND/3.3V |

---

## 📲 Usage

1. Flash the sketch to your ESP32.
2. The ESP32 starts in **Access Point mode**:
    - SSID: `ESP32-Morse`
    - Password: `alphazero`
3. Connect your phone/PC to this WiFi network.
4. Open a browser and go to the IP shown on the LCD (default: `192.168.4.1`).
5. Enter your message and adjust speed if desired.
6. Press **Send** → The buzzer, LED, and LCD will play/display your Morse message.

---

## ⚙️ Configuration

- **Morse speed**: adjustable via the web UI (40–2000 ms per unit).
- **Tone frequency**: currently set to simple HIGH/LOW toggling.
For a cleaner beep, you can replace `buzzOn()`/`buzzOff()` with `ledcWriteTone()`.

---

## 🚀 Future Improvements

- Add STA mode (connect to existing WiFi instead of AP only).
- Use non‑blocking timing (`millis()`) for smoother multitasking.
- Add option to change buzzer tone frequency from the web UI.

---

## 📜 License

This project is open‑source. Feel free to use, modify, and share.
