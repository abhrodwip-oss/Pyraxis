#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>

// ==================================================
// 1. CONNECT TO PHONE HOTSPOT (STATION MODE)
// Set these to the exact phone hotspot name and password.
// House B and the device viewing the website must be on the same hotspot.
// ==================================================
const char* WIFI_SSID = "Galaxy A14 AB";
const char* WIFI_PASSWORD = "Capricorn@9";
WebServer server(80);

// ==================================================
// 2. UART2 COMMUNICATION
// House A GPIO17 TX2 -> House B GPIO16 RX2
// ==================================================
#define UART2_RX_PIN 16
#define UART2_TX_PIN 17
#define UART_BAUD_RATE 9600

// ==================================================
// 3. OUTPUT PINS
// ==================================================
#define RED_LED_PIN   32
#define GREEN_LED_PIN 18
#define BUZZER_PIN    33

// ==================================================
// 4. OLED CONFIGURATION
// ==================================================
#define OLED_SDA_PIN 21
#define OLED_SCL_PIN 22
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDRESS 0x3C

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// ==================================================
// 5. SYSTEM DATA
// ==================================================
String systemState = "WAITING";
String flameStatus = "UNKNOWN";
int coADC = 0;
float temperatureC = NAN;
float humidityPct = NAN;
bool oledAvailable = false;
bool dataReceived = false;
unsigned long lastReceiveTime = 0;
const unsigned long DATA_TIMEOUT_MS = 5000;

// Embedded webpage: served directly by the ESP32.
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>FireWatch - House B</title>
<style>
:root{color-scheme:dark;--bg:#0b1220;--card:#141f33;--muted:#9caec8;--line:#283650}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:#f4f7fb;font-family:Arial,Helvetica,sans-serif;padding:18px}
main{max-width:900px;margin:auto}
header{display:flex;justify-content:space-between;align-items:center;gap:12px;flex-wrap:wrap;margin-bottom:18px}
h1{font-size:clamp(24px,5vw,36px);margin:0}
.sub{color:var(--muted);margin-top:6px;font-size:14px}
.pill{border:1px solid var(--line);border-radius:999px;padding:8px 12px;color:var(--muted);font-size:13px}
.status{padding:22px;border-radius:18px;margin-bottom:16px;background:#253248;border:1px solid var(--line)}
.status.safe{background:#103b2c;border-color:#1d8055}
.status.fire,.status.error{background:#4b1720;border-color:#e34855}
.status h2{font-size:clamp(28px,6vw,42px);margin:0 0 8px}
.status p{margin:0;color:#d8e2ef}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(150px,1fr));gap:12px}
.card{background:var(--card);border:1px solid var(--line);border-radius:15px;padding:18px;min-height:120px}
.label{color:var(--muted);font-size:13px;margin-bottom:12px}
.value{font-size:clamp(23px,4vw,32px);font-weight:700;overflow-wrap:anywhere}
.unit{font-size:14px;color:var(--muted);font-weight:400}
footer{color:var(--muted);font-size:13px;margin-top:18px;line-height:1.6}
</style>
</head>
<body>
<main>
<header>
 <div><h1>FireWatch</h1><div class="sub">House B · Local live sensor monitor</div></div>
 <div class="pill" id="connection">Connecting to House B…</div>
</header>
<section class="status" id="statusCard">
 <h2 id="state">WAITING</h2><p id="stateDetail">Waiting for sensor data from House A.</p>
</section>
<section class="grid">
 <article class="card"><div class="label">Flame sensor</div><div class="value" id="flame">—</div></article>
 <article class="card"><div class="label">CO sensor ADC</div><div class="value" id="co">—</div></article>
 <article class="card"><div class="label">Temperature</div><div class="value" id="temp">—</div></article>
 <article class="card"><div class="label">Humidity</div><div class="value" id="humidity">—</div></article>
</section>
<footer>
 <div>Last sensor update: <span id="updated">Waiting…</span></div>
 <div>This page is hosted by the House B ESP32. Keep the viewing device connected to the same phone hotspot as House B.</div>
</footer>
</main>
<script>
async function refreshData(){
 try{
  const r=await fetch('/data',{cache:'no-store'});
  if(!r.ok) throw new Error('HTTP '+r.status);
  const d=await r.json();
  document.getElementById('connection').textContent='Connected to House B';
  document.getElementById('state').textContent=d.state;
  document.getElementById('flame').textContent=d.flame;
  document.getElementById('co').textContent=d.co_adc;
  document.getElementById('temp').innerHTML=d.temp===null?'—':Number(d.temp).toFixed(1)+' <span class="unit">°C</span>';
  document.getElementById('humidity').innerHTML=d.humidity===null?'—':Number(d.humidity).toFixed(1)+' <span class="unit">%</span>';
  document.getElementById('updated').textContent=d.updated_ms===null?'No sensor data yet':Math.round(d.updated_ms/1000)+' seconds since ESP32 boot';
  const card=document.getElementById('statusCard');
  card.className='status '+(d.state==='FIRE'?'fire':d.state==='COMM ERROR'?'error':d.state==='SAFE'?'safe':'');
  document.getElementById('stateDetail').textContent=
    d.state==='FIRE'?'FIRE DETECTED — follow your emergency procedure.':
    d.state==='COMM ERROR'?'Communication lost: no recent data from House A.':
    d.state==='SAFE'?'No fire detected by the current sensor readings.':
    'Waiting for sensor data from House A.';
 }catch(e){document.getElementById('connection').textContent='Connection lost';}
}
refreshData();setInterval(refreshData,1000);
</script>
</body>
</html>
)rawliteral";

// ==================================================
// 6. OUTPUT CONTROL
// ==================================================
void applyState() {
  if (systemState == "FIRE" || systemState == "COMM ERROR") {
    digitalWrite(RED_LED_PIN, HIGH);
    digitalWrite(GREEN_LED_PIN, LOW);
    digitalWrite(BUZZER_PIN, HIGH);
  } else {
    digitalWrite(RED_LED_PIN, LOW);
    digitalWrite(GREEN_LED_PIN, HIGH);
    digitalWrite(BUZZER_PIN, LOW);
  }
}

// ==================================================
// 7. OLED DISPLAY
// ==================================================
void updateOLED() {
  if (!oledAvailable) return;

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("HOUSE B - RECEIVER");
  display.drawLine(0, 10, 127, 10, SSD1306_WHITE);

  display.setCursor(0, 14);
  display.print("STATE: ");
  display.println(systemState);
  display.setCursor(0, 25);
  display.print("Flame: ");
  display.println(flameStatus);
  display.setCursor(0, 36);
  display.print("CO ADC: ");
  display.println(coADC);
  display.setCursor(0, 46);
  display.print("Temp: ");
  if (isnan(temperatureC)) display.println("NA");
  else { display.print(temperatureC, 1); display.println(" C"); }
  display.setCursor(0, 56);
  display.print("Humidity: ");
  if (isnan(humidityPct)) display.println("NA");
  else { display.print(humidityPct, 1); display.print("%"); }
  display.display();
}

void showStartupScreen() {
  if (!oledAvailable) return;
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("HOUSE B");
  display.println();
  display.println("UART2 Receiver");
  display.println("Phone hotspot mode");
  if (WiFi.status() == WL_CONNECTED) {
    display.print("IP: ");
    display.println(WiFi.localIP());
  } else {
    display.println("Wi-Fi not connected");
  }
  display.display();
}

// ==================================================
// 8. LOCAL WEBSITE HANDLERS
// ==================================================
void handleRoot() {
  server.send_P(200, "text/html", INDEX_HTML);
}

void handleData() {
  String json = "{";
  json += "\"state\":\"" + systemState + "\",";
  json += "\"flame\":\"" + flameStatus + "\",";
  json += "\"co_adc\":" + String(coADC) + ",";
  json += "\"temp\":";
  json += (isnan(temperatureC) ? String("null") : String(temperatureC, 2));
  json += ",\"humidity\":";
  json += (isnan(humidityPct) ? String("null") : String(humidityPct, 2));
  json += ",\"updated_ms\":";
  json += dataReceived ? String(millis() - lastReceiveTime) : "null";
  json += "}";
  server.send(200, "application/json", json);
}

void startLocalWebsite() {
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.println();
  Serial.print("Connecting to phone hotspot: ");
  Serial.println(WIFI_SSID);

  unsigned long startedAt = millis();
  while (WiFi.status() != WL_CONNECTED &&
         millis() - startedAt < 20000) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("Connected to phone hotspot.");
    Serial.print("House B website: http://");
    Serial.println(WiFi.localIP());
    Serial.println("Open this address on a device connected to the SAME hotspot.");
  } else {
    Serial.println("ERROR: Could not connect to phone hotspot.");
    Serial.println("Check hotspot name/password and select 2.4 GHz compatibility mode.");
    Serial.println("House B will retry in the background.");
  }

  server.on("/", HTTP_GET, handleRoot);
  server.on("/data", HTTP_GET, handleData);
  server.onNotFound([]() {
    server.send(404, "text/plain", "Not found. Use the House B IP shown in Serial Monitor.");
  });
  server.begin();
  Serial.println("Local web server started on port 80.");
}

// ==================================================
// 9. PARSE HOUSE A MESSAGE
// ==================================================
bool parseMessage(String message) {
  message.trim();
  if (message.length() == 0) return false;

  String newState = "";
  String newFlame = flameStatus;
  int newCO = coADC;
  float newTemperature = temperatureC;
  float newHumidity = humidityPct;
  bool gotState = false;
  int start = 0;

  while (start < message.length()) {
    int end = message.indexOf(';', start);
    if (end < 0) end = message.length();
    String field = message.substring(start, end);
    int equalsPosition = field.indexOf('=');

    if (equalsPosition > 0) {
      String key = field.substring(0, equalsPosition);
      String value = field.substring(equalsPosition + 1);
      key.trim();
      value.trim();

      if (key == "state") {
        if (value == "FIRE" || value == "SAFE") {
          newState = value;
          gotState = true;
        }
      } else if (key == "flame") {
        newFlame = value;
      } else if (key == "coADC") {
        newCO = value.toInt();
      } else if (key == "temp") {
        newTemperature = (value == "NA") ? NAN : value.toFloat();
      } else if (key == "humidity") {
        newHumidity = (value == "NA") ? NAN : value.toFloat();
      }
    }
    start = end + 1;
  }

  if (!gotState) return false;
  systemState = newState;
  flameStatus = newFlame;
  coADC = newCO;
  temperatureC = newTemperature;
  humidityPct = newHumidity;
  return true;
}

// ==================================================
// 10. RECEIVE UART DATA
// ==================================================
void receiveData() {
  static String incomingMessage = "";
  while (Serial2.available() > 0) {
    char incomingChar = (char)Serial2.read();

    if (incomingChar == '\n') {
      incomingMessage.trim();
      if (parseMessage(incomingMessage)) {
        dataReceived = true;
        lastReceiveTime = millis();
        applyState();
        updateOLED();

        Serial.println("\n=== HOUSE A DATA RECEIVED ===");
        Serial.print("State: "); Serial.println(systemState);
        Serial.print("Flame: "); Serial.println(flameStatus);
        Serial.print("CO ADC: "); Serial.println(coADC);
        Serial.print("Temperature: ");
        if (isnan(temperatureC)) Serial.println("NA");
        else { Serial.print(temperatureC, 1); Serial.println(" C"); }
        Serial.print("Humidity: ");
        if (isnan(humidityPct)) Serial.println("NA");
        else { Serial.print(humidityPct, 1); Serial.println(" %"); }
        Serial.println("=============================");
      } else {
        Serial.print("Invalid UART message: ");
        Serial.println(incomingMessage);
      }
      incomingMessage = "";
    } else if (incomingChar != '\r') {
      if (incomingMessage.length() < 200) incomingMessage += incomingChar;
      else {
        incomingMessage = "";
        Serial.println("UART message too long; discarded.");
      }
    }
  }
}

// ==================================================
// 11. COMMUNICATION TIMEOUT
// ==================================================
void checkCommunicationTimeout() {
  if (!dataReceived) return;
  if (millis() - lastReceiveTime > DATA_TIMEOUT_MS) {
    dataReceived = false;
    systemState = "COMM ERROR";
    applyState();
    updateOLED();
    Serial.println("WARNING: House A communication lost!");
  }
}

// ==================================================
// 12. SETUP
// ==================================================
void setup() {
  Serial.begin(115200);
  Serial2.begin(UART_BAUD_RATE, SERIAL_8N1, UART2_RX_PIN, UART2_TX_PIN);

  pinMode(RED_LED_PIN, OUTPUT);
  pinMode(GREEN_LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(RED_LED_PIN, LOW);
  digitalWrite(GREEN_LED_PIN, HIGH);
  digitalWrite(BUZZER_PIN, LOW);

  Wire.begin(OLED_SDA_PIN, OLED_SCL_PIN);
  oledAvailable = display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS);

  if (oledAvailable) Serial.println("OLED initialized successfully.");
  else {
    Serial.println("OLED initialization failed. Check wiring and address.");
  }

  startLocalWebsite();
  showStartupScreen();

  Serial.println("\nHOUSE B INITIALIZED");
  Serial.println("USB Serial Monitor: 115200 baud");
  Serial.println("UART2 baud rate: 9600");
  Serial.println("RX2 = GPIO16, TX2 = GPIO17");
  Serial.println("Green LED = GPIO18");
  Serial.println("Waiting for House A data...");
}

// ==================================================
// 13. MAIN LOOP
// ==================================================
void loop() {
  receiveData();
  checkCommunicationTimeout();
  server.handleClient();

  // Retry if the hotspot was unavailable during startup.
  static unsigned long lastWiFiRetry = 0;
  if (WiFi.status() != WL_CONNECTED &&
      millis() - lastWiFiRetry >= 10000) {
    lastWiFiRetry = millis();
    Serial.println("Retrying phone hotspot connection...");
    WiFi.disconnect();
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  }
  delay(2);
}
