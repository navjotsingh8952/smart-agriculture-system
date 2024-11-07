#include <DHT.h>
#include <Wire.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClient.h>
#include <Arduino_JSON.h>
#include <WiFiClientSecure.h>
#define SSID "ADMIN12345"
#define PASS "ADMIN12345"
#define ID 34
HTTPClient http;
WiFiClient wifiClient;

#define DHTTYPE DHT11
#define DHTPIN 23
#define MOISTURE_PIN 36
#define BUZZER_PIN 15

#define LDR_PIN 12
#define LIGHT_BULB 26
#define WATER_PUMP 14
// RE and DE Pins set the RS485 module to Receiver or Transmitter mode
#define RE 19     // GPIO pin for RE
#define DE 18     // GPIO pin for DE
#define RO 16     // GPIO pin for RO - RX
#define DI 17     // GPIO pin for DI - TX 
#define PH_PIN 35
DHT dht(DHTPIN, DHTTYPE);
HardwareSerial modbus(2);
// Modbus RTU requests for reading NPK values
const byte nitro[] = {0x01, 0x03, 0x00, 0x1e, 0x00, 0x01, 0xe4, 0x0c};
const byte phos[] = {0x01, 0x03, 0x00, 0x1f, 0x00, 0x01, 0xb5, 0xcc};
const byte pota[] = {0x01, 0x03, 0x00, 0x20, 0x00, 0x01, 0x85, 0xc0};
// A variable used to store NPK values
byte values[11];
void setup() {
  Serial.begin(9600);
  dht.begin();
  // Set the baud rate for the Modbus communication
  modbus.begin(9600, SERIAL_8N1, RO, DI);  // RX = GPIO 16, TX = GPIO 17
  // Define pin modes for RE and DE
  pinMode(RE, OUTPUT);
  pinMode(DE, OUTPUT);

  pinMode(MOISTURE_PIN, INPUT);
  pinMode(PH_PIN, INPUT);
  pinMode(LDR_PIN, INPUT);

  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LIGHT_BULB, OUTPUT);
  pinMode(WATER_PUMP, OUTPUT);


  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(LIGHT_BULB, LOW);
  digitalWrite(WATER_PUMP, LOW);
  initWiFi();
  beep(2);
  Serial.println("Initialized all modules");
  delay(1000);
}

float temperatureValue, humidityValue, moistureValue, phValue;
byte val1, val2, val3;
String lightValue = "OFF";
bool isLight = false, isPump = false;
void loop() {
  getValuesFromSensor();
  printOnSerial();
  doOperate();
  sendDataToServer();
  delay(1000);
}
void doOperate() {
  if (lightValue == "OFF") {
    if (isLight) {
      beep(1);
      digitalWrite(LIGHT_BULB, LOW);
      isLight = false;
    }

  } else {
    if (!isLight) {
      beep(1);
      digitalWrite(LIGHT_BULB, HIGH);
      isLight = true;
    }

  }

  if (moistureValue < 20) {
    if (!isPump) {
      beep(1);
      digitalWrite(WATER_PUMP, HIGH);
      isPump = true;
    }

  } else {
    if (isPump) {
      beep(1);
      digitalWrite(WATER_PUMP, LOW);
      isPump = false;
    }
  }
}
void getValuesFromSensor() {
  // Read Temperature and Humidity
  temperatureValue = dht.readTemperature();
  humidityValue = dht.readHumidity();
  if (isnan(humidityValue) || isnan(temperatureValue)) {
    humidityValue = 0;
    temperatureValue = 0;
  }
  // Read Moisture Sensor
  moistureValue = 100 - ((analogRead(MOISTURE_PIN) / 4095.0) * 100);

  // Read pH Sensor
  int phValueRaw = analogRead(PH_PIN);
  float phVoltage = (phValueRaw * 3.3) / 4095.0;  // Convert to voltage
  phValue = 3.5 * phVoltage;                      // Example calculation for pH

  getNPKvalues();
}
void getNPKvalues() {
  val1 = nitrogen();
  delay(250);
  val2 = phosphorous();
  delay(250);
  val3 = potassium();
  delay(250);
}
void printOnSerial() {
  Serial.print("Temperature: ");
  Serial.print(temperatureValue);
  Serial.print(" C, Humidity: ");
  Serial.print(humidityValue);
  Serial.print(" %, Moisture: ");
  Serial.print(moistureValue);
  Serial.print(" %, pH: ");
  Serial.print(phValue, 2);
  Serial.print(", Nitrogen: ");
  Serial.print(val1);
  Serial.print("mg/kg, Phosphorous: ");
  Serial.print(val2);
  Serial.print("mg/kg, Potassium: ");
  Serial.print(val3);
  Serial.println(" mg/kg");
}
void beep(int times) {
  while (times--) {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(100);
    digitalWrite(BUZZER_PIN, LOW);
    delay(100);
  }
}

void sendDataToServer() {
  if (WiFi.status() == WL_CONNECTED) {
    String url = String("https://codingprojects.help/api/set_values.php?id=") + String(ID) +
                 "&field1=" + String(temperatureValue) +
                 "&field2=" + String(humidityValue) +
                 "&field3=" + String(moistureValue) +
                 "&field4=" + String(phValue) +
                 "&field5=" + String(val1) +
                 "&field6=" + String(val2) +
                 "&field7=" + String(val3) +
                 "&field8=" + String(lightValue);
    Serial.println(url);
    WiFiClientSecure client;
    client.setInsecure();  // Skip SSL certificate verification (not recommended for production)
    HTTPClient https;
    https.begin(client, url);  // Specify the URL and client
    int code = https.GET();
    if (code == 200) {
      String payload = https.getString();
      Serial.println(payload);
      https.end();  // Close the connection
    } else {
      Serial.print("HTTP GET request failed with code: ");
      Serial.println(code);
      https.end();  // Close the connection
    }
  } else {
    initWiFi();
  }
}
void initWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(SSID, PASS);
  unsigned long s_time = millis();
  Serial.println("Connecting to WiFi ..");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print('.');
    if (millis() - s_time > 5000)
      break;
    delay(500);
  }
  Serial.print("WiFi Connected ");
  Serial.println(WiFi.localIP());
}

byte nitrogen() {
  digitalWrite(DE, HIGH);  // Set RS485 to Transmit mode
  digitalWrite(RE, HIGH);
  delay(10);

  if (modbus.write(nitro, sizeof(nitro)) == 8) {
    digitalWrite(DE, LOW);  // Set RS485 to Receive mode
    digitalWrite(RE, LOW);
    delay(10);  // Wait for the response

    for (byte i = 0; i < 7; i++) {
      values[i] = modbus.read();
      Serial.print(values[i], HEX);
    }
    Serial.println();
  }

  return values[4];  // Return nitrogen value
}

byte phosphorous() {
  digitalWrite(DE, HIGH);  // Set RS485 to Transmit mode
  digitalWrite(RE, HIGH);
  delay(10);

  if (modbus.write(phos, sizeof(phos)) == 8) {
    digitalWrite(DE, LOW);  // Set RS485 to Receive mode
    digitalWrite(RE, LOW);
    delay(10);  // Wait for the response

    for (byte i = 0; i < 7; i++) {
      values[i] = modbus.read();
      Serial.print(values[i], HEX);
    }
    Serial.println();
  }

  return values[4];  // Return phosphorous value
}

byte potassium() {
  digitalWrite(DE, HIGH);  // Set RS485 to Transmit mode
  digitalWrite(RE, HIGH);
  delay(10);

  if (modbus.write(pota, sizeof(pota)) == 8) {
    digitalWrite(DE, LOW);  // Set RS485 to Receive mode
    digitalWrite(RE, LOW);
    delay(10);  // Wait for the response

    for (byte i = 0; i < 7; i++) {
      values[i] = modbus.read();
      Serial.print(values[i], HEX);
    }
    Serial.println();
  }

  return values[4];  // Return potassium value
}
