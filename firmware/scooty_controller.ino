#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

#define DEVICE_NAME         "RV-Scooty-BLE"
#define SERVICE_UUID        "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define CMD_CHAR_UUID       "beb5483e-36e1-4688-b7f5-ea07361b26a8"
#define TELEMETRY_CHAR_UUID "c8c0a708-e361-4b5e-a365-98fa6b0a836f"

// पिन कॉन्फ़िगरेशन (Active LOW रिले के लिए)
const int PIN_IGNITION = 25;
const int PIN_LOCK     = 26;
const int PIN_LIGHT    = 27;
const int PIN_HORN     = 14;
const int PIN_VOLTAGE  = 34;

// वोल्टेज डिवाइडर कैलिब्रेशन (R1 = 100kΩ, R2 = 3.3kΩ) - मल्टीमीटर से मैच करें
const float VOLTAGE_MULTIPLIER = 31.3;
const float ADC_REF_VOLTAGE    = 3.3;
const int   ADC_MAX_VALUE      = 4095;

BLECharacteristic *pTelemetryChar = nullptr;
bool deviceConnected = false;
bool oldDeviceConnected = false;

bool isOn      = false;
bool isLocked  = true;  // डिफ़ॉल्ट रूप से लॉक अवस्था में
bool isLightOn = false;

unsigned long lastTelemetryMs = 0;
const unsigned long TELEMETRY_INTERVAL_MS = 1000;

float readBatteryVoltage() {
  long sum = 0;
  const int samples = 16;
  for (int i = 0; i < samples; i++) {
    sum += analogRead(PIN_VOLTAGE);
    delay(2);
  }
  float avgRaw = (float)sum / samples;
  float pinVolt = (avgRaw / ADC_MAX_VALUE) * ADC_REF_VOLTAGE;
  return pinVolt * VOLTAGE_MULTIPLIER;
}

void sendTelemetry() {
  if (!deviceConnected || pTelemetryChar == nullptr) return;

  float voltage = readBatteryVoltage();
  char payload[128];
  snprintf(
    payload,
    sizeof(payload),
    "{\"v\":%.2f,\"on\":%s,\"locked\":%s,\"light\":%s}",
    voltage,
    isOn ? "true" : "false",
    isLocked ? "true" : "false",
    isLightOn ? "true" : "false"
  );

  pTelemetryChar->setValue(payload);
  pTelemetryChar->notify();
}

class MyServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer *pServer) override {
    deviceConnected = true;
  }

  void onDisconnect(BLEServer *pServer) override {
    deviceConnected = false;
  }
};

class MyCommandCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *pCharacteristic) override {
    std::string rxValue = pCharacteristic->getValue();
    if (rxValue.length() == 0) return;

    String cmd = String(rxValue.c_str());
    cmd.trim();

    if (cmd == "POWER_ON" && !isLocked) {
      isOn = true;
      digitalWrite(PIN_IGNITION, LOW);
    } else if (cmd == "POWER_OFF") {
      isOn = false;
      digitalWrite(PIN_IGNITION, HIGH);
    } else if (cmd == "LOCK_ON") {
      isLocked = true;
      isOn = false;
      digitalWrite(PIN_IGNITION, HIGH);
      digitalWrite(PIN_LOCK, LOW);
    } else if (cmd == "LOCK_OFF") {
      isLocked = false;
      digitalWrite(PIN_LOCK, HIGH);
    } else if (cmd == "LIGHT_TOGGLE") {
      isLightOn = !isLightOn;
      digitalWrite(PIN_LIGHT, isLightOn ? LOW : HIGH);
    } else if (cmd == "HORN_BEEP") {
      digitalWrite(PIN_HORN, LOW);
      delay(250);
      digitalWrite(PIN_HORN, HIGH);
    }

    // कमांड के तुरंत बाद नया स्टेटस भेजें
    sendTelemetry();
  }
};

void setup() {
  Serial.begin(115200);

  // Active LOW रिले: HIGH = OFF, LOW = ON
  pinMode(PIN_IGNITION, OUTPUT);
  pinMode(PIN_LOCK, OUTPUT);
  pinMode(PIN_LIGHT, OUTPUT);
  pinMode(PIN_HORN, OUTPUT);
  pinMode(PIN_VOLTAGE, INPUT);

  digitalWrite(PIN_IGNITION, HIGH);
  digitalWrite(PIN_LOCK, LOW);      // डिफ़ॉल्ट रूप से लॉक
  digitalWrite(PIN_LIGHT, HIGH);
  digitalWrite(PIN_HORN, HIGH);

  analogReadResolution(12);

  // BLE Server Setup
  BLEDevice::init(DEVICE_NAME);
  BLEServer *pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());

  BLEService *pService = pServer->createService(SERVICE_UUID);

  // Command Characteristic (Write)
  BLECharacteristic *pCmdChar = pService->createCharacteristic(
    CMD_CHAR_UUID,
    BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_NR
  );
  pCmdChar->setCallbacks(new MyCommandCallbacks());

  // Telemetry Characteristic (Read + Notify)
  pTelemetryChar = pService->createCharacteristic(
    TELEMETRY_CHAR_UUID,
    BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY
  );
  pTelemetryChar->addDescriptor(new BLE2902());

  pService->start();

  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(true);
  pAdvertising->setMinPreferred(0x06);
  pAdvertising->setMinPreferred(0x12);
  BLEDevice::startAdvertising();

  Serial.println("RV-Scooty-BLE ready and advertising...");
}

void loop() {
  // हर 1 सेकंड में टेलीमेट्री भेजें
  if (deviceConnected && (millis() - lastTelemetryMs >= TELEMETRY_INTERVAL_MS)) {
    lastTelemetryMs = millis();
    sendTelemetry();
  }

  // डिस्कनेक्ट होने पर दोबारा advertising शुरू करें
  if (!deviceConnected && oldDeviceConnected) {
    delay(500);
    BLEDevice::startAdvertising();
    oldDeviceConnected = deviceConnected;
  }

  if (deviceConnected && !oldDeviceConnected) {
    oldDeviceConnected = deviceConnected;
    sendTelemetry();
  }
}
