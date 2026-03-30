/*
 * FINAL PROJECT - 3 SENSORS
 * This code reads:
 * 1. Pulse/BPM (Manual calculation)
 * 2. Water Flow (Interrupt-based)
 * 3. Temperature (DHT11)
 *
 * It displays all 3 values on an I2C LCD and sends them
 * to ThingSpeak fields 1, 2, and 3.
 */

// =================================================================
// --- 1. INCLUDE LIBRARIES ---
// =================================================================
#include <Wire.h>               // For I2C (needed for LCD)
#include <LiquidCrystal_I2C.h>  // For LCD
#include <SoftwareSerial.h>       // For ESP-01
#include <DHT.h>                  // For Temperature Sensor

// =================================================================
// --- 2. USER CONFIGURATION (FILL THESE IN) ---
// =================================================================
String WIFI_SSID = "vivo V27";
String WIFI_PASS = "Vivo1234";
String THINGSPEAK_API_KEY = "YBWBRLV9KYDMKFFS";

// =================================================================
// --- 3. PIN DEFINITIONS ---
// =================================================================
const int PULSE_PIN = A0;         // Pulse sensor 'S' pin
const int FLOW_SENSOR_PIN = 2;    // Must be on interrupt pin 2 or 3
const int DHT_PIN = 4;            // DHT11 Data Pin (connect to D4)
#define DHT_TYPE DHT11

SoftwareSerial espSerial(10, 11); // Arduino RX, TX

// =================================================================
// --- 4. GLOBAL OBJECTS & VARIABLES ---
// =================================================================
LiquidCrystal_I2C lcd(0x27, 16, 2); 
DHT dht(DHT_PIN, DHT_TYPE);       // DHT object

// Water Flow
volatile unsigned long flowPulseCount = 0;
float flowRate = 0.0;
unsigned long lastFlowRead = 0;

// Temperature
float temperature = 0.0;        // Temperature variable

// Timers
unsigned long lastDisplayUpdate = 0;
unsigned long lastCloudUpdate = 0;

// --- New BPM Calculator Variables ---
int myBPM = 0;
int rawPulseValue = 0;
int pulseThreshold = 550; // <--- YOU MUST CHANGE THIS VALUE
unsigned long lastBeatTime = 0;
bool beatStarted = false;

// =================================================================
// --- 5. INTERRUPT SERVICE ROUTINE (ISR) ---
// =================================================================
void flowCounter() {
  flowPulseCount++;
}

// =================================================================
// --- 6. SETUP() ---
// =================================================================
void setup() {
  Serial.begin(9600);
  Wire.begin();
  dht.begin();                    // Start DHT sensor

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("System Booting...");

  // --- Init Water Flow Sensor ---
  pinMode(FLOW_SENSOR_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(FLOW_SENSOR_PIN), flowCounter, FALLING);
  lastFlowRead = millis();

  // --- CRITICAL: BAUD RATE ---
  // Change this to 115200 if 9600 fails!
  // We found that 115200 worked in our tests.
  espSerial.begin(9600);    
  
  delay(2000);
  
  // --- Connect to WiFi on Startup ---
  lcd.clear();
  lcd.print("Connecting WiFi...");
  Serial.println("Connecting to WiFi...");
  connectWiFi(); // Attempt to connect
  
  delay(2000); // Pause to show the "Connected/Failed" message
  
  lcd.clear();
  lcd.print("System Online");
  Serial.println("System Online");  
}

// =================================================================
// --- 7. LOOP() ---
// =================================================================
void loop() {
  unsigned long currentMillis = millis();

  // --- 1. Read Pulse and Calculate BPM ---
  rawPulseValue = analogRead(PULSE_PIN);
  unsigned long timeSinceLastBeat = currentMillis - lastBeatTime;

  if (rawPulseValue > pulseThreshold && beatStarted == false && timeSinceLastBeat > 300) {
    beatStarted = true;
    myBPM = 60000 / timeSinceLastBeat;
    lastBeatTime = currentMillis;
    if (myBPM > 200) { myBPM = 0; } // Filter bad readings
  } 
  else if (rawPulseValue < (pulseThreshold - 20)) {
    beatStarted = false;
  }
  
  // --- 2. Calculate Water Flow (Every 1 second) ---
  if (currentMillis - lastFlowRead >= 1000) {
    noInterrupts();
    unsigned long pulseCount = flowPulseCount;
    flowPulseCount = 0; 
    interrupts();
    flowRate = (float)pulseCount / 7.5;
    lastFlowRead = currentMillis;
  }

  // --- 3. Read Temperature (Every 2 seconds) ---
  if (currentMillis - lastDisplayUpdate >= 2000) {
    float t = dht.readTemperature();
    if (!isnan(t)) { // Check if the read was successful
      temperature = t;
    }
    
    // --- 4. Update the LCD (Every 2 seconds) ---
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("BPM:");
    lcd.print(myBPM);
    lcd.print(" T:");
    lcd.print(temperature, 1); // 1 decimal
    
    lcd.setCursor(0, 1);
    lcd.print("Flow: ");
    lcd.print(flowRate);
    
    lastDisplayUpdate = currentMillis;
  }
  
  // --- 5. Send to Cloud (Every 30 seconds) ---
  if (currentMillis - lastCloudUpdate >= 30000) {
    sendDataToCloud(myBPM, flowRate, temperature);
    lastCloudUpdate = currentMillis;
  }
}

// =================================================================
// --- 8. HELPER FUNCTIONS ---
// =================================================================

// Helper function to read ESP-01 responses
String readEspResponse(unsigned int timeout) {
  String response = "";
  unsigned long start = millis();
  while (millis() - start < timeout) {
    if (espSerial.available()) {
      response += (char)espSerial.read();
    }
  }
  return response;
}

// --- Connect to WiFi (IMPROVED FUNCTION) ---
void connectWiFi() {
  // Set to Station mode
  espSerial.println("AT+CWMODE=1");
  readEspResponse(1000); // Read and discard response
  
  // Connect to WiFi
  String cmd = "AT+CWJAP=\"" + WIFI_SSID + "\",\"" + WIFI_PASS + "\"";
  espSerial.println(cmd);
  Serial.println("Connecting... this may take a while...");

  // --- This is the new part ---
  // Wait 10 seconds (10000ms) for a response
  String response = readEspResponse(10000); 
  Serial.print("ESP Response: ");
  Serial.println(response);

  // Check if the response contains "OK" or "CONNECTED"
  if (response.indexOf("OK") != -1 || response.indexOf("CONNECTED") != -1) {
    lcd.clear();
    lcd.print("WiFi Connected!");
    Serial.println("--- WiFi Connected! ---");
  } else {
    lcd.clear();
    lcd.print("WiFi Failed!");
    Serial.println("--- WiFi Failed! ---");
  }
}


// --- Sends 3 values to ThingSpeak ---
void sendDataToCloud(int bpm, float flow, float temp) {
  
  Serial.println("--- Sending Data to Cloud ---");
  
  String cmd = "AT+CIPSTART=\"TCP\",\"api.thingspeak.com\",80";
  espSerial.println(cmd);
  Serial.println("Connecting to ThingSpeak...");
  Serial.print("ESP Response: ");
  Serial.println(readEspResponse(3000));  

  // This line has the typo "S" removed
  String data = "GET /update?api_key=" + THINGSPEAK_API_KEY + "&field1=" + String(bpm) + "&field2=" + String(flow) + "&field3=" + String(temp);
  
  cmd = "AT+CIPSEND=" + String(data.length() + 2); // +2 for \r\n
  espSerial.println(cmd);
  Serial.println("Telling ESP data length...");
  Serial.print("ESP Response: ");
  Serial.println(readEspResponse(2000));
  
  espSerial.println(data);
  Serial.println("Sending data...");
  Serial.print("ESP Response: ");
  Serial.println(readEspResponse(3000));  
  
  espSerial.println("AT+CIPCLOSE");
  Serial.println("Closing connection.");
  Serial.print("ESP Response: ");
  Serial.println(readEspResponse(1000));
}