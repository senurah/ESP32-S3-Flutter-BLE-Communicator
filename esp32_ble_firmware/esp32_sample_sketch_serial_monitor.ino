#include "lionbitsupport.h"
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

#define SERVICE_UUID        "12345678-1234-1234-1234-1234567890ab"
#define CHARACTERISTIC_UUID "87654321-4321-4321-4321-ba0987654321"

/* ---------- ULTRASONIC ADDED ---------- */
#define TRIG_PIN D12   // D12
#define ECHO_PIN D15   // D15
unsigned long lastUltrasonicUpdate = 0;
/* ------------------------------------ */

BLECharacteristic *pCharacteristic;
bool deviceConnected = false;
String lastMessage = "";

// ---------- FUNCTION TO READ ULTRASONIC DISTANCE ----------
float getUltrasonicDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  
  if (duration > 0) {
    float distance = (duration * 0.034) / 2;
    if (distance > 0 && distance < 400) {
      return distance;
    }
  }
  return -1; // Return -1 for invalid reading
}

// ---------- BLE SERVER CALLBACK ----------
class MyServerCallbacks : public BLEServerCallbacks {

  void onConnect(BLEServer* pServer) {
    deviceConnected = true;
    TextDisplay("CONNECTED");
    Serial.println("BLE Connected");
  }

  void onDisconnect(BLEServer* pServer) {
    deviceConnected = false;
    TextDisplay("WAITING");
    Serial.println("BLE Disconnected");
    BLEDevice::startAdvertising();
  }
};

// ---------- RECEIVE DATA CALLBACK ----------
class MyCallbacks : public BLECharacteristicCallbacks {

  void onWrite(BLECharacteristic *pCharacteristic) {

    String receivedText = pCharacteristic->getValue();
    receivedText.trim();

    if (receivedText.length() == 0) return;

    Serial.print("Received: ");
    Serial.println(receivedText);

    // Handle sensor read requests (READ:S1, READ:S2, etc.)
    if (receivedText.startsWith("READ:")) {
      String sensor = receivedText.substring(5); // Extract sensor name (S1, S2, etc.)
      String response = "";
      
      // Read ultrasonic sensor
      float distance = getUltrasonicDistance();
      
      if (distance > 0) {
        // Send S1
        response = String("S1:") + " A " + String(distance, 1);
        Serial.print("Sending: ");
        Serial.println(response);
        pCharacteristic->setValue(response.c_str());
        pCharacteristic->notify();
        delay(50);
        
        // Send S2
        response = String("S2:") + " B " + String(distance, 1);
        Serial.print("Sending: ");
        Serial.println(response);
        pCharacteristic->setValue(response.c_str());
        pCharacteristic->notify();
        delay(50);
        
        // Send S3
        response = String("S3:") + " C " + String(distance, 1);
        Serial.print("Sending: ");
        Serial.println(response);
        pCharacteristic->setValue(response.c_str());
        pCharacteristic->notify();
        delay(50);
        
        // Send S4
        response = String("S4:") + " D " + String(distance, 1);
        Serial.print("Sending: ");
        Serial.println(response);
        pCharacteristic->setValue(response.c_str());
        pCharacteristic->notify();
        delay(50);
        
        // Send S5
        response = String("S5:") + " E " + String(distance, 1);
        Serial.print("Sending: ");
        Serial.println(response);
        pCharacteristic->setValue(response.c_str());
        pCharacteristic->notify();
        delay(50);
        
        // Send S6
        response = String("S6:") + " F " + String(distance, 1);
        Serial.print("Sending: ");
        Serial.println(response);
        pCharacteristic->setValue(response.c_str());
        pCharacteristic->notify();
        delay(50);
        
        // Send S7
        response = String("S7:") + " G " + String(distance, 1);
        Serial.print("Sending: ");
        Serial.println(response);
        pCharacteristic->setValue(response.c_str());
        pCharacteristic->notify();
        
      } else {
        response = "S1:0"; // No valid reading
        pCharacteristic->setValue(response.c_str());
        pCharacteristic->notify();
      }
      
      return; // Don't update lastMessage or display for READ commands
    }

    if (receivedText == lastMessage) return;
    lastMessage = receivedText;

    if (receivedText.equalsIgnoreCase("clear")) {
      ClsDis();
      lastMessage = "";
    }
    else {
      TextDisplay(receivedText);
    }
  }
};

void setup() {

  Serial.begin(115200);
  lionStart();

  /* ---------- ULTRASONIC ADDED ---------- */
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  TextColor(ST7735_YELLOW);
  TextSize(2);
  /* ------------------------------------ */

  TextDisplay("STARTING");
  delay(1000);

  BLEDevice::init("LionBit_BLE");

  BLEServer *pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());

  BLEService *pService = pServer->createService(SERVICE_UUID);

  pCharacteristic = pService->createCharacteristic(
                      CHARACTERISTIC_UUID,
                      BLECharacteristic::PROPERTY_WRITE |
                      BLECharacteristic::PROPERTY_READ |
                      BLECharacteristic::PROPERTY_NOTIFY
                    );

  pCharacteristic->setCallbacks(new MyCallbacks());
  pCharacteristic->addDescriptor(new BLE2902());

  pService->start();
  BLEDevice::getAdvertising()->start();

  TextDisplay("WAITING");
  Serial.println("BLE Ready");
}

void loop() {

  /* ---------- ULTRASONIC ADDED ---------- */
  // Do not overwrite display if BLE message is showing
  if (lastMessage != "") return;

  if (millis() - lastUltrasonicUpdate >= 1000) {
    lastUltrasonicUpdate = millis();

    float distance = getUltrasonicDistance();

    ClsDis();
    TextDisplay("OBJECT ");
    TextDisplay("DISTANCE ");

    if (distance > 0) {
      TextDisplay(String(distance, 1) + " CM");
    } else {
      TextDisplay("NOT DETECTED");
    }
  }
  /* ------------------------------------ */
}
