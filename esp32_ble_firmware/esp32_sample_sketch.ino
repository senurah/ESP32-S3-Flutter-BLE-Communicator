#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// Display configuration
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// You can define your own UUIDs.:
#define SERVICE_UUID        "12345678-1234-1234-1234-1234567890ab"
#define CHARACTERISTIC_UUID "abcd1234-0000-1000-8000-00805f9b34fb"

// Store last 3 commands for display
String lastCommands[3] = {"", "", ""};
int commandIndex = 0;

BLEServer* pServer = nullptr;
BLECharacteristic* pCharacteristic = nullptr;

// Flags to keep track of device connection
bool deviceConnected = false;

// Create a callback class to handle server events
class MyServerCallbacks: public BLEServerCallbacks {
    void onConnect(BLEServer* pServer) {
      deviceConnected = true;
      Serial.println("BLE Client Connected!");
      
      // Update display
      display.clearDisplay();
      display.setTextSize(1);
      display.setTextColor(SSD1306_WHITE);
      display.setCursor(0, 0);
      display.println(F("Status: CONNECTED"));
      display.println(F("-------------"));
      display.println(F("Ready to receive"));
      display.println(F("commands..."));
      display.display();
    }

    void onDisconnect(BLEServer* pServer) {
      deviceConnected = false;
      Serial.println("BLE Client Disconnected!");
      
      // Update display
      display.clearDisplay();
      display.setTextSize(1);
      display.setTextColor(SSD1306_WHITE);
      display.setCursor(0, 0);
      display.println(F("Status: DISCONNECTED"));
      display.println(F("-------------"));
      display.println(F("Waiting for"));
      display.println(F("connection..."));
      display.display();
      
      // Clear command history
      for (int i = 0; i < 3; i++) {
        lastCommands[i] = "";
      }
      commandIndex = 0;
      
      // Restart advertising so other devices can connect again
      pServer->getAdvertising()->start();
    }
};

  // Create a callback class to handle characteristic read/write requests
  class MyCallbacks: public BLECharacteristicCallbacks {
      
      //Return data onwrite "GET_DATA"
      void onWrite(BLECharacteristic *pCharacteristic) {
      String rxValue = pCharacteristic->getValue();

      if (rxValue.length() > 0) {
        Serial.print("Received: ");
        Serial.println(rxValue);
        
        // Update display with the received command
        updateDisplay(rxValue);
        
        // Process specific commands
        if (rxValue == "GET_DATA") {
            // Example: Send fake sensor data
            String message = "Temp: 27.3°C | Humidity: 45%";
            pCharacteristic->setValue(message.c_str());
            pCharacteristic->notify();
            Serial.println("Sent sensor data to app.");
        }
        // Handle LED commands
        else if (rxValue.startsWith("LED:")) {
          Serial.println("LED command received");
          // Parse and handle LED control
        }
        // Handle digital pin commands (D2:ON, D5:OFF, etc.)
        else if (rxValue.indexOf("D") == 0 && rxValue.indexOf(":") > 0) {
          handleDigitalPinCommand(rxValue);
        }
        // Handle movement commands (F, B, L, R, S, etc.)
        else if (rxValue == "F" || rxValue == "B" || rxValue == "L" || 
                 rxValue == "R" || rxValue == "S" || rxValue == "STOP") {
          Serial.print("Movement command: ");
          Serial.println(rxValue);
          // Handle vehicle movement
        }
        // Handle horn
        else if (rxValue.startsWith("HORN:")) {
          Serial.println(rxValue);
        }
        // Handle headlight
        else if (rxValue.startsWith("HEADLIGHT:")) {
          Serial.println(rxValue);
        }
      }
  }

};

void setup() {
  Serial.begin(115200);
  Serial.println("Starting BLE work!");
  // Initialize display
  if(!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("SSD1306 allocation failed"));
    // Continue anyway, display functions will just not work
  } else {
    Serial.println("Display initialized");
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);
    display.println(F("ESP32-S3 BLE"));
    display.println(F("Waiting for"));
    display.println(F("connection..."));
    display.display();
  }
  // 1. Initialize the BLE device
  BLEDevice::init("ESP32-S3-BLE-Example");  // This is the device name you’ll see on your phone

  // 2. Create the BLE Server
  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());

  // 3. Create a BLE Service
  BLEService *pService = pServer->createService(SERVICE_UUID);

  // 4. Create a BLE Characteristic
  pCharacteristic = pService->createCharacteristic(
                      CHARACTERISTIC_UUID,
                      BLECharacteristic::PROPERTY_READ   |
                      BLECharacteristic::PROPERTY_WRITE  |
                      BLECharacteristic::PROPERTY_NOTIFY |
                      BLECharacteristic::PROPERTY_INDICATE
                    );

  pCharacteristic->setCallbacks(new MyCallbacks());

  // Add a 2902 descriptor if you want notify/indicate to work in many apps
  pCharacteristic->addDescriptor(new BLE2902());

  // 5. Start the Service
  pService->start();

  // 6. Start advertising
  BLEAdvertising* pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  // By default, the ESP32 will advertise using the device name set above
  pAdvertising->setScanResponse(true);
  pAdvertising->setMinPreferred(0x06);  // functions that help with iPhone connections issue
  pAdvertising->setMinPreferred(0x12);

  BLEDevice::startAdvertising();
  Serial.println("BLE advertising started...");
}

void loop() {

  // If connected, we can send a periodic notification (optional example)
  if (deviceConnected) {
    // For demonstration, send a simple string (or sensor data)
    static unsigned long lastSend = 0;
    if (millis() - lastSend > 2000) { // send every 2 seconds
      lastSend = millis();

      // Example data
      String message = "Hello from ESP32-S3: ";
      message += String(millis()/1000);
      pCharacteristic->setValue(message.c_str());
      pCharacteristic->notify();  // push to the client if it's subscribed
      Serial.println("Notified value: " + message);
    }
  }
  delay(10);
}

// Function to update display with received commands
void updateDisplay(String command) {
  // Store command in history
  lastCommands[commandIndex] = command;
  commandIndex = (commandIndex + 1) % 3;
  
  // Clear and update display
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  
  // Title
  display.setCursor(0, 0);
  display.println(F("BLE Commands:"));
  display.println(F("-------------"));
  
  // Show last 3 commands
  int yPos = 20;
  for (int i = 0; i < 3; i++) {
    int idx = (commandIndex - 1 - i + 3) % 3;
    if (lastCommands[idx].length() > 0) {
      display.setCursor(0, yPos);
      // Truncate if too long
      String displayCmd = lastCommands[idx];
      if (displayCmd.length() > 16) {
        displayCmd = displayCmd.substring(0, 13) + "...";
      }
      display.println(displayCmd);
      yPos += 12;
    }
  }
  
  display.display();
  Serial.println("Display updated: " + command);
}

// Function to handle digital pin commands like "D2:ON", "D5:OFF"
void handleDigitalPinCommand(String command) {
  int colonPos = command.indexOf(':');
  if (colonPos > 0) {
    String pinStr = command.substring(1, colonPos); // Extract pin number
    String state = command.substring(colonPos + 1); // Extract ON/OFF
    
    int pinNumber = pinStr.toInt();
    
    Serial.print("Pin D");
    Serial.print(pinNumber);
    Serial.print(" set to ");
    Serial.println(state);
    
    // Configure and set the pin
    pinMode(pinNumber, OUTPUT);
    if (state == "ON") {
      digitalWrite(pinNumber, HIGH);
    } else if (state == "OFF") {
      digitalWrite(pinNumber, LOW);
    }
  }
}
