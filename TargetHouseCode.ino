#include <DHT.h>
#include <SPI.h>
#include <LoRa.h>

// =====================================================
//                 PIN DEFINITIONS
// =====================================================

// -------------------- SENSORS -------------------------

#define FLAME_SENSOR_PIN 34
#define MQ7_PIN          35

#define DHT_PIN          4
#define DHT_TYPE         DHT22

DHT dht(DHT_PIN, DHT_TYPE);


// ------------------ PUSH BUTTONS ----------------------

#define FLAME_BUTTON_PIN       13
#define CO_BUTTON_PIN          14
#define TEMP_BUTTON_PIN        27
#define FIRE_CONFIRM_BUTTON    22
#define RESET_BUTTON_PIN       21


// -------------------- RELAYS --------------------------

#define RELAY_PUMP_PIN         26
#define RELAY_ISOLATION_PIN    25


// ------------------- INDICATORS -----------------------

#define RED_LED_PIN            32
#define GREEN_LED_PIN          2
#define BUZZER_PIN             33


// ---------------------- LORA --------------------------

#define LORA_SCK               18
#define LORA_MISO              19
#define LORA_MOSI              23
#define LORA_SS                5
#define LORA_RST               16
#define LORA_DIO0              17

#define LORA_FREQUENCY         433E6


// =====================================================
//              RELAY CONFIGURATION
// =====================================================

// Most single-channel relay modules are ACTIVE LOW.
// If your relay behaves oppositely, swap LOW and HIGH.

#define RELAY_ON   LOW
#define RELAY_OFF  HIGH


// =====================================================
//              THRESHOLD VALUES
// =====================================================

#define CO_THRESHOLD           2000

#define DEMO_CO_VALUE          3000
#define DEMO_TEMPERATURE       50.0


// =====================================================
//              SYSTEM VARIABLES
// =====================================================

bool fireConfirmed = false;

unsigned long lastSensorDisplay = 0;
const unsigned long DISPLAY_INTERVAL = 3000;


// =====================================================
//                      SETUP
// =====================================================

void setup()
{
  Serial.begin(115200);

  delay(1000);

  Serial.println();
  Serial.println("==========================================");
  Serial.println(" MULTI-CONDITION FIRE RESPONSE SYSTEM");
  Serial.println(" HOUSE A - ESP32 WROOM");
  Serial.println("==========================================");


  // ===================================================
  // SENSOR PINS
  // ===================================================

  pinMode(FLAME_SENSOR_PIN, INPUT);
  pinMode(MQ7_PIN, INPUT);


  // ===================================================
  // PUSH BUTTONS
  // ===================================================

  pinMode(FLAME_BUTTON_PIN, INPUT_PULLUP);
  pinMode(CO_BUTTON_PIN, INPUT_PULLUP);
  pinMode(TEMP_BUTTON_PIN, INPUT_PULLUP);
  pinMode(FIRE_CONFIRM_BUTTON, INPUT_PULLUP);
  pinMode(RESET_BUTTON_PIN, INPUT_PULLUP);


  // ===================================================
  // OUTPUT PINS
  // ===================================================

  pinMode(RELAY_PUMP_PIN, OUTPUT);
  pinMode(RELAY_ISOLATION_PIN, OUTPUT);

  pinMode(RED_LED_PIN, OUTPUT);
  pinMode(GREEN_LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);


  // ===================================================
  // NORMAL SYSTEM STATE
  // ===================================================

  digitalWrite(RELAY_PUMP_PIN, RELAY_OFF);

  // Relay OFF means NC remains connected.
  // Therefore demo electrical LED remains ON normally.
  digitalWrite(RELAY_ISOLATION_PIN, RELAY_OFF);

  digitalWrite(RED_LED_PIN, LOW);
  digitalWrite(GREEN_LED_PIN, HIGH);
  digitalWrite(BUZZER_PIN, LOW);


  // ===================================================
  // START DHT22
  // ===================================================

  dht.begin();


  // ===================================================
  // START LORA
  // ===================================================

  SPI.begin(
    LORA_SCK,
    LORA_MISO,
    LORA_MOSI,
    LORA_SS
  );

  LoRa.setPins(
    LORA_SS,
    LORA_RST,
    LORA_DIO0
  );


  Serial.println();
  Serial.println("Initializing LoRa...");


  if (!LoRa.begin(LORA_FREQUENCY))
  {
    Serial.println("LoRa initialization FAILED!");

    Serial.println("Check LoRa connections.");

    // Continue running the rest of the system
    // even if LoRa fails.
  }
  else
  {
    Serial.println("LoRa initialized successfully.");
  }


  Serial.println();
  Serial.println("SYSTEM READY");
  Serial.println("Live sensor monitoring started.");
  Serial.println();
}


// =====================================================
//                       LOOP
// =====================================================

void loop()
{

  // ===================================================
  // READ PUSH BUTTONS
  // ===================================================

  bool flameButtonPressed =
    digitalRead(FLAME_BUTTON_PIN) == LOW;

  bool coButtonPressed =
    digitalRead(CO_BUTTON_PIN) == LOW;

  bool tempButtonPressed =
    digitalRead(TEMP_BUTTON_PIN) == LOW;

  bool fireButtonPressed =
    digitalRead(FIRE_CONFIRM_BUTTON) == LOW;

  bool resetButtonPressed =
    digitalRead(RESET_BUTTON_PIN) == LOW;


  // ===================================================
  // RESET BUTTON
  // ===================================================

  if (resetButtonPressed)
  {
    resetSystem();

    delay(500);

    return;
  }


  // ===================================================
  // FIRE CONFIRM BUTTON
  // ===================================================

  if (fireButtonPressed && !fireConfirmed)
  {
    activateFireResponse();

    delay(500);

    return;
  }


  // ===================================================
  // IF FIRE IS ALREADY CONFIRMED
  // KEEP SYSTEM IN FIRE STATE
  // ===================================================

  if (fireConfirmed)
  {
    Serial.println();
    Serial.println("FIRE STATE ACTIVE");
    Serial.println("Press RESET to restore normal operation.");

    delay(3000);

    return;
  }


  // ===================================================
  // INDIVIDUAL BUTTON DEMONSTRATIONS
  // ===================================================

  if (flameButtonPressed)
  {
    showFlameDemo();

    delay(3000);

    return;
  }


  if (coButtonPressed)
  {
    showCODemo();

    delay(3000);

    return;
  }


  if (tempButtonPressed)
  {
    showTemperatureDemo();

    delay(3000);

    return;
  }


  // ===================================================
  // NORMAL LIVE SENSOR MONITORING
  // ===================================================

  if (millis() - lastSensorDisplay >= DISPLAY_INTERVAL)
  {
    lastSensorDisplay = millis();

    showLiveSensorData();
  }
}


// =====================================================
//             LIVE SENSOR DATA FUNCTION
// =====================================================

void showLiveSensorData()
{

  int flameState = digitalRead(FLAME_SENSOR_PIN);

  int coValue = analogRead(MQ7_PIN);

  float temperature = dht.readTemperature();

  float humidity = dht.readHumidity();


  Serial.println();
  Serial.println("------------------------------------------");
  Serial.println("         LIVE SENSOR READINGS");
  Serial.println("------------------------------------------");


  // FLAME SENSOR

  Serial.println();

  Serial.println("KY-026 FLAME SENSOR:");

  if (flameState == LOW)
  {
    Serial.println("Flame Status: DETECTED");
  }
  else
  {
    Serial.println("Flame Status: NO FLAME");
  }


  // MQ-7 SENSOR

  Serial.println();

  Serial.println("MQ-7 CO SENSOR:");

  Serial.print("Live ADC Value: ");

  Serial.println(coValue);

  Serial.print("Threshold: ");

  Serial.println(CO_THRESHOLD);

  if (coValue > CO_THRESHOLD)
  {
    Serial.println("Status: ABOVE THRESHOLD");
  }
  else
  {
    Serial.println("Status: NORMAL");
  }


  // DHT22 SENSOR

  Serial.println();

  Serial.println("DHT22:");

  if (isnan(temperature) || isnan(humidity))
  {
    Serial.println("DHT22 Reading Failed!");
  }
  else
  {
    Serial.print("Temperature: ");

    Serial.print(temperature);

    Serial.println(" C");


    Serial.print("Humidity: ");

    Serial.print(humidity);

    Serial.println(" %");
  }


  Serial.println();

  Serial.println("SYSTEM STATUS: NORMAL");

  Serial.println("------------------------------------------");
}


// =====================================================
//            FLAME BUTTON DEMONSTRATION
// =====================================================

void showFlameDemo()
{

  Serial.println();
  Serial.println("==========================================");

  Serial.println(" FLAME CONDITION DEMONSTRATION");

  Serial.println("==========================================");

  Serial.println();

  Serial.println("KY-026:");

  Serial.println("Simulated Reading: FLAME DETECTED");

  Serial.println("Condition: ACTIVE / OVER THRESHOLD");

  Serial.println();

  Serial.println("NO FIRE RESPONSE ACTIVATED");

  Serial.println("Pump: OFF");

  Serial.println("Alarm: OFF");

  Serial.println("System is waiting for fire confirmation.");

  Serial.println("==========================================");
}


// =====================================================
//             CO BUTTON DEMONSTRATION
// =====================================================

void showCODemo()
{

  Serial.println();
  Serial.println("==========================================");

  Serial.println(" CO CONDITION DEMONSTRATION");

  Serial.println("==========================================");

  Serial.println();

  Serial.println("MQ-7 CO SENSOR:");

  Serial.print("Simulated ADC Value: ");

  Serial.println(DEMO_CO_VALUE);

  Serial.print("Threshold: ");

  Serial.println(CO_THRESHOLD);

  Serial.println("Condition: ABOVE THRESHOLD");

  Serial.println();

  Serial.println("NO FIRE RESPONSE ACTIVATED");

  Serial.println("Pump: OFF");

  Serial.println("Alarm: OFF");

  Serial.println("System is waiting for fire confirmation.");

  Serial.println("==========================================");
}


// =====================================================
//       TEMPERATURE BUTTON DEMONSTRATION
// =====================================================

void showTemperatureDemo()
{

  Serial.println();
  Serial.println("==========================================");

  Serial.println(" TEMPERATURE CONDITION DEMONSTRATION");

  Serial.println("==========================================");

  Serial.println();

  Serial.println("DHT22:");

  Serial.print("Simulated Temperature: ");

  Serial.print(DEMO_TEMPERATURE);

  Serial.println(" C");

  Serial.println("Condition: RAPID TEMPERATURE RISE");

  Serial.println();

  Serial.println("NO FIRE RESPONSE ACTIVATED");

  Serial.println("Pump: OFF");

  Serial.println("Alarm: OFF");

  Serial.println("System is waiting for fire confirmation.");

  Serial.println("==========================================");
}


// =====================================================
//              FIRE RESPONSE ACTIVATION
// =====================================================

void activateFireResponse()
{

  fireConfirmed = true;


  Serial.println();
  Serial.println();
  Serial.println("##########################################");

  Serial.println("         !!! FIRE CONFIRMED !!!");

  Serial.println("##########################################");


  // ===================================================
  // PUMP ON
  // ===================================================

  digitalWrite(RELAY_PUMP_PIN, RELAY_ON);


  // ===================================================
  // ELECTRICAL ISOLATION
  // ===================================================

  // Activates Relay 2.
  // COM disconnects from NC.
  // Demo electrical load LED switches OFF.

  digitalWrite(
    RELAY_ISOLATION_PIN,
    RELAY_ON
  );


  // ===================================================
  // FIRE INDICATORS
  // ===================================================

  digitalWrite(RED_LED_PIN, HIGH);

  digitalWrite(GREEN_LED_PIN, LOW);

  digitalWrite(BUZZER_PIN, HIGH);


  // ===================================================
  // SERIAL MONITOR DISPLAY
  // ===================================================

  Serial.println();

  Serial.println("EMERGENCY RESPONSE ACTIVATED:");

  Serial.println();

  Serial.println("1. Water Pump          -> ON");

  Serial.println("2. Electrical Load     -> ISOLATED / OFF");

  Serial.println("3. Red Warning LED     -> ON");

  Serial.println("4. Green Normal LED    -> OFF");

  Serial.println("5. Local Buzzer        -> ON");

  Serial.println("6. LoRa Fire Alert     -> SENT");


  // ===================================================
  // SEND LORA FIRE ALERT
  // ===================================================

  sendFireAlert();


  Serial.println();

  Serial.println("SYSTEM WILL REMAIN IN FIRE STATE");

  Serial.println("UNTIL RESET BUTTON IS PRESSED.");

  Serial.println("##########################################");
}


// =====================================================
//                SEND LORA ALERT
// =====================================================

void sendFireAlert()
{

  // Read latest real sensor values

  int flameState = digitalRead(FLAME_SENSOR_PIN);

  int coValue = analogRead(MQ7_PIN);

  float temperature = dht.readTemperature();

  float humidity = dht.readHumidity();


  LoRa.beginPacket();

  LoRa.print("FIRE_ALERT");

  LoRa.print("|HOUSE=A");

  LoRa.print("|FLAME=");

  if (flameState == LOW)
  {
    LoRa.print("DETECTED");
  }
  else
  {
    LoRa.print("NO_FLAME");
  }


  LoRa.print("|CO_ADC=");

  LoRa.print(coValue);


  LoRa.print("|TEMP=");

  LoRa.print(temperature);


  LoRa.print("|HUM=");

  LoRa.print(humidity);


  LoRa.print("|STATUS=FIRE_CONFIRMED");


  LoRa.endPacket();


  Serial.println();

  Serial.println("LoRa alert transmission attempted.");
}


// =====================================================
//                   RESET SYSTEM
// =====================================================

void resetSystem()
{

  fireConfirmed = false;


  Serial.println();
  Serial.println("==========================================");

  Serial.println("             SYSTEM RESET");

  Serial.println("==========================================");


  // ===================================================
  // PUMP OFF
  // ===================================================

  digitalWrite(RELAY_PUMP_PIN, RELAY_OFF);


  // ===================================================
  // RESTORE ELECTRICAL LOAD
  // ===================================================

  digitalWrite(
    RELAY_ISOLATION_PIN,
    RELAY_OFF
  );


  // ===================================================
  // NORMAL INDICATORS
  // ===================================================

  digitalWrite(RED_LED_PIN, LOW);

  digitalWrite(GREEN_LED_PIN, HIGH);

  digitalWrite(BUZZER_PIN, LOW);


  // ===================================================
  // SEND RESET MESSAGE THROUGH LORA
  // ===================================================

  LoRa.beginPacket();

  LoRa.print("SYSTEM_RESET|HOUSE=A");

  LoRa.endPacket();


  Serial.println();

  Serial.println("Pump: OFF");

  Serial.println("Electrical Load: RESTORED");

  Serial.println("Red LED: OFF");

  Serial.println("Green LED: ON");

  Serial.println("Buzzer: OFF");

  Serial.println();

  Serial.println("Returning to live sensor monitoring...");

  Serial.println("==========================================");
}
