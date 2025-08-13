// ESP32 Morse Web Portal -> Active buzzer + LED
// Works with Arduino core for ESP32 v3.x

#include <WiFi.h>
#include <WebServer.h>
#include <LiquidCrystal_I2C.h>

// Pins
const int BUZZER_PIN = 5;    // GPIO4 -> Buzzeer +
const int LED_PIN    = 2;    // onboard LED and external LED via resistor

// LCD object (address 0x27, 16 columns, 2 rows)
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Tone frequency for buzzer (Hz)
const int TONE_FREQUENCY = 1000;

// Timing (ms per "unit")
unsigned int unitMs = 120; // dot = 1 unit, dash = 3 units

// Web server
WebServer server(80);

// Morse tables
const char* morseLetters[] = {
  ".-", "-...", "-.-.", "-..", ".", "..-.", "--.", "....", "..", ".---", "-.-", ".-..", "--",
  "-.", "---", ".--.", "--.-", ".-.", "...", "-", "..-", "...-", ".--", "-..-", "-.--", "--.."
};
const char* morseDigits[] = {
  "-----", ".----", "..---", "...--", "....-", ".....", "-....", "--...", "---..", "----."
};

const char* getMorseForChar(char c) {
  if (c >= 'a' && c <= 'z') c = c - 'a' + 'A';
  if (c >= 'A' && c <= 'Z') return morseLetters[c - 'A'];
  if (c >= '0' && c <= '9') return morseDigits[c - '0'];
  switch (c) {
    case '.': return ".-.-.-";
    case ',': return "--..--";
    case '?': return "..--..";
    case '\'': return ".----.";
    case '!': return "-.-.--";
    case '/': return "-..-.";
    case '(': return "-.--.";
    case ')': return "-.--.-";
    case '&': return ".-...";
    case ':': return "---...";
    case ';': return "-.-.-.";
    case '=': return "-...-";
    case '+': return ".-.-.";
    case '-': return "-....-";
    case '_': return "..--.-";
    case '"': return ".-..-.";
    case '$': return "...-..-";
    case '@': return ".--.-.";
    default: return nullptr;
  }
}

// Call this after WiFi setup
void initLCD() {
  lcd.begin();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("ESP32 Morse");
  lcd.setCursor(0, 1);
  lcd.print("AP: " + WiFi.softAPIP().toString());
}

void updateIdleLCD() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("ESP32 Morse");
  lcd.setCursor(0, 1);
  lcd.print("Unit:" + String(unitMs) + "ms Ready");
}

// ---- buzzer helpers ----
void buzzOn() {
  digitalWrite(BUZZER_PIN, HIGH);  // Turn buzzer ON
  digitalWrite(LED_PIN, HIGH);     // LED ON
}

void buzzOff() {
  digitalWrite(BUZZER_PIN, LOW);   // Turn buzzer OFF
  digitalWrite(LED_PIN, LOW);      // LED OFF
}

// Play a single character's morse representation
void playMorseChar(char ch) {
  const char* seq = getMorseForChar(ch);
  if (!seq) return;
  for (size_t i = 0; seq[i] != '\0'; ++i) {
    if (seq[i] == '.') {
      buzzOn();
      delay(unitMs);
      buzzOff();
    } else if (seq[i] == '-') {
      buzzOn();
      delay(unitMs * 3);
      buzzOff();
    }
    delay(unitMs); // intra-element gap
  }
  delay(unitMs * 2); // letter gap
}

// Play a complete message
void playMorseMessage(const String &msg) {
  int len = msg.length();
  int pos = 0;
  while (pos < len) {
    while (pos < len && isspace(msg[pos])) pos++;
    if (pos >= len) break;
    int start = pos;
    while (pos < len && !isspace(msg[pos])) pos++;
    String word = msg.substring(start, pos);
    for (unsigned int i = 0; i < word.length(); ++i) {
      playMorseChar(word[i]);
    }
    delay(unitMs * 4); // extra gap to make word gap = 7 units
  }
}

// Updated Display Code
unsigned long lastScrollTime = 0;
int scrollPos = 0;
String scrollMsg;

void updateLCDScrollDuringPlay() {
  unsigned long now = millis();
  if (now - lastScrollTime >= unitMs * 6) { // adjust scroll speed
    lcd.setCursor(0, 1);
    lcd.print(scrollMsg.substring(scrollPos, scrollPos + 16) + "                "); // pad with spaces
    scrollPos++;
    if (scrollPos > (int)scrollMsg.length() - 16) {
      scrollPos = 0; // wrap around
    }
    lastScrollTime = now;
  }
}

void playMorseCharWithScroll(char ch) {
  const char* seq = getMorseForChar(ch);
  if (!seq) return;

  // Update top line with current character
  lcd.setCursor(0, 0);
  lcd.print("Playing Morse: ");
  lcd.print(ch);
  lcd.print("   "); // clear trailing chars if shorter

  // Play the morse pattern for the character
  for (size_t i = 0; seq[i] != '\0'; ++i) {
    if (seq[i] == '.') {
      buzzOn();
      unsigned long start = millis();
      while (millis() - start < unitMs) {
        updateLCDScrollDuringPlay();
      }
      buzzOff();
    } 
    else if (seq[i] == '-') {
      buzzOn();
      unsigned long start = millis();
      while (millis() - start < unitMs * 3) {
        updateLCDScrollDuringPlay();
      }
      buzzOff();
    }
    // Gap between dots/dashes in same letter
    unsigned long gapStart = millis();
    while (millis() - gapStart < unitMs) {
      updateLCDScrollDuringPlay();
    }
  }

  // Gap after character
  unsigned long letterGap = millis();
  while (millis() - letterGap < unitMs * 2) {
    updateLCDScrollDuringPlay();
  }
}

void playMorseMessageWithScroll(const String &msg) {
  scrollMsg = msg;
  scrollPos = 0;
  lastScrollTime = 0;

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Playing Morse");
  lcd.setCursor(0, 1);
  lcd.print(scrollMsg.substring(0, 16));

  int len = msg.length();
  int pos = 0;
  while (pos < len) {
    while (pos < len && isspace(msg[pos])) pos++;
    if (pos >= len) break;
    int start = pos;
    while (pos < len && !isspace(msg[pos])) pos++;
    String word = msg.substring(start, pos);
    for (unsigned int i = 0; i < word.length(); ++i) {
      playMorseCharWithScroll(word[i]);
    }
    unsigned long wordGap = millis();
    while (millis() - wordGap < unitMs * 4) {
      updateLCDScrollDuringPlay();
    }
  }
}

// ---- web handlers ----
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="utf-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1" />
  <title>ESP32 Morse Sender</title>
  <style>
    body {
      font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
      background: #f0f2f5;
      color: #333;
      max-width: 480px;
      margin: 40px auto;
      padding: 20px;
      border-radius: 8px;
      box-shadow: 0 4px 12px rgb(0 0 0 / 0.1);
      box-sizing: border-box;
    }
    h2 {
      text-align: center;
      color: #0078d7;
      margin-bottom: 20px;
      font-size: 1.8rem;
    }
    p.description {
      text-align: center;
      font-size: 1rem;
      margin-bottom: 30px;
      color: #555;
    }
    input[type="text"], input[type="number"] {
      width: 100%;
      padding: 10px 12px;
      font-size: 1.1rem;
      border: 1.5px solid #ccc;
      border-radius: 4px;
      box-sizing: border-box;
      transition: border-color 0.3s ease;
    }
    input[type="text"]:focus, input[type="number"]:focus {
      border-color: #0078d7;
      outline: none;
    }
    label {
      display: flex;
      flex-wrap: wrap;
      align-items: center;
      margin: 20px 0 30px 0;
      font-weight: 600;
      font-size: 1rem;
      color: #444;
      gap: 10px;
    }
    label input[type="number"] {
      flex-shrink: 0;
      width: 100px;
    }
    button {
      width: 100%;
      padding: 14px;
      background-color: #0078d7;
      border: none;
      color: white;
      font-size: 1.2rem;
      font-weight: 600;
      border-radius: 6px;
      cursor: pointer;
      transition: background-color 0.3s ease;
      user-select: none;
    }
    button:hover {
      background-color: #005ea1;
    }
    #status {
      margin-top: 25px;
      font-weight: 600;
      text-align: center;
      color: #0078d7;
      min-height: 1.2em;
      user-select: text;
    }

    /* Responsive tweaks */
    @media (max-width: 400px) {
      body {
        margin: 20px 10px;
        padding: 15px;
        max-width: 100%;
      }
      h2 {
        font-size: 1.5rem;
      }
      label {
        font-size: 0.9rem;
      }
      label input[type="number"] {
        width: 80px;
      }
      button {
        font-size: 1.1rem;
        padding: 12px;
      }
    }
  </style>
</head>
<body>
  <h2>ESP32 Morse Sender</h2>
  <p class="description">Enter English text and press Send. ESP32 will beep and blink Morse code.</p>

  <input id="text" type="text" placeholder="Type your message here..." autocomplete="off" />
  
  <label for="unit">
    Speed (ms per unit):
    <input id="unit" type="number" value="120" min="40" max="1000" />
  </label>

  <button onclick="send()">Send</button>
  <p id="status"></p>

  <script>
    function send() {
      const textInput = document.getElementById('text');
      const unitInput = document.getElementById('unit');
      const status = document.getElementById('status');

      const t = encodeURIComponent(textInput.value.trim());
      const u = encodeURIComponent(unitInput.value);

      if (!t) {
        status.innerText = 'Please enter some text first.';
        textInput.focus();
        return;
      }

      status.innerText = 'Sending...';

      fetch('/send?text=' + t + '&unit=' + u)
        .then(response => response.text())
        .then(text => {
          status.innerText = text === 'OK' ? 'Message sent!' : text;
        })
        .catch(error => {
          status.innerText = 'Error: ' + error;
        });
    }
  </script>
</body>
</html>
)rawliteral";

void handleRoot() {
  server.send_P(200, "text/html", index_html);
}

void handleSend() {
  String text = server.arg("text");
  String unitArg = server.arg("unit");
  if (unitArg.length() > 0) {
    unsigned int newUnit = unitArg.toInt();
    if (newUnit >= 40 && newUnit <= 2000) unitMs = newUnit;
  }
  server.send(200, "text/plain", "OK");
  if (text.length() > 0) {
    playMorseMessageWithScroll(text);
    updateIdleLCD();
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  // Starting WiFi Access Point only
  WiFi.mode(WIFI_AP);
  WiFi.softAP("ESP32-Morse", "alphazero");

  // LCD
  initLCD();

  Serial.println();
  Serial.print("AP IP: ");
  Serial.println(WiFi.softAPIP());

  // Start server
  server.on("/", handleRoot);
  server.on("/send", HTTP_GET, handleSend);
  server.begin();
  Serial.println("HTTP server started");
}

void loop() {
  server.handleClient();
}
