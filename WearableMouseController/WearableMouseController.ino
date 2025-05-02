// Written by Samantha Ballesteros and Shatayu Mehta 2025
// Attributions: IMU data streaming example by Don Coleman and Sandeep Mistry for gesture control

#include <ArduinoBLE.h>
#include <Arduino_BMI270_BMM150.h>

// Input pins
const int hallA = 4;     
const int hallB = 6;
const int button = 2;

// Contstants
const unsigned long stabilizationThreshold = 50;  // noise in the transition from pressed to not pressed
const float accelerationThreshold = 2.5;  // total G's before a gesture is recognized

// Previous state for hall effect sensor A
int lastA = HIGH;

// State variables for the push button, used to eliminate noise in the transition pressed <--> not pressed
int lastButtonState = LOW;
int stabilizedButtonState = LOW;
unsigned long lastButtonStateChange = 0;  // time since last state change

// State variables for gesture controlled, using the same approach for the button to reduce noise
bool lastGestureState = false;
bool stabilizedGestureState = false;
unsigned long lastGestureStateChange = 0; // time since last state change

// Set up BLE service and UUIDs
BLEService mouseControlService("19B10000-E8F2-537E-4F6C-D104768A1214");
BLEStringCharacteristic controlCharacteristic("19B10001-E8F2-537E-4F6C-D104768A1214", BLERead | BLENotify, 10);

void setup() {
  // Initialize serial output
  Serial.begin(9600);
  Serial.println("Starting mouse control sketch...");

  // Initialize state for hall effect sensors (INPUT_PULLUP uses the Arduino's pull-up resistor)
  pinMode(hallA, INPUT_PULLUP);
  pinMode(hallB, INPUT_PULLUP);
  lastA = digitalRead(hallA);

  // Initialize state for the push button
  pinMode(button, INPUT);

  // Initialize BLE and don't proceed to loop() if BLE init failed
  if (!BLE.begin()) {
    Serial.println("Starting BLE failed!");
    while (1);
  }

  // Init more BLE state, and start advertising for connection
  BLE.setLocalName("Nano33BLEMouseControl");
  BLE.setAdvertisedService(mouseControlService);
  mouseControlService.addCharacteristic(controlCharacteristic);
  BLE.addService(mouseControlService);
  controlCharacteristic.writeValue("idle");
  BLE.advertise();
  Serial.println("Bluetooth device active, waiting for connections...");
}

void loop() {
  // Try to find a device to connect to
  BLEDevice device = BLE.central();

  // If a device has been found, execute mouse logic until no longer connected
  if (device) {
    while (device.connected()) {
      // ---------------------------------- SCROLL WHEEL ----------------------------------
      int a = digitalRead(hallA);
      int b = digitalRead(hallB);
      // The wheel has been moved if the state of the first hall effect sensor changes from HIGH -> LOW
      if (a == LOW && lastA == HIGH) {
        String direction = "";
        if (b == LOW) {
          direction = "RIGHT"; // clockwise
        } else {
          direction = "LEFT";  // counter clockwise
        }
        Serial.println(direction); //  TODO: remove
        controlCharacteristic.writeValue(direction); // Send reading over BLE
      }
      lastA = a;

      // ------------------------------------- BUTTON -------------------------------------
      int buttonState = digitalRead(button);

      // If the current reading is different from the previous reading, reset the timer
      if (buttonState != lastButtonState) {
          lastButtonStateChange = millis();
      }

      // If the button state hasn't changed for 50ms, execute button logic
      unsigned long currentTime = millis();
      if ((currentTime - lastButtonStateChange) > stabilizationThreshold) {
          // Check if the state has changed from the last stabilized state (to ignore noise)
          if (buttonState != stabilizedButtonState) {
              stabilizedButtonState = buttonState;
              // Trigger the click once the button is released and send BLE alert
              if (stabilizedButtonState == LOW) {
                  controlCharacteristic.writeValue("CLICK");
              }
          }
      }
      lastButtonState = buttonState;

      // ------------------------------------- GESTURE ------------------------------------
      // Check if acceleration values are available from IMU
      if (IMU.accelerationAvailable()) {
        // Read IMU acceleration values
        float aX, aY, aZ;
        IMU.readAcceleration(aX, aY, aZ);
        float totalAcceleration = fabs(aX) + fabs(aY) + fabs(aZ);

        // Set state to true if acceleration has reached the threshold, false otherwise
        bool gestureState = (totalAcceleration > accelerationThreshold) ? true : false

        // Reset timer if state change
        if (gestureState != lastGestureState) {
          lastGestureStateChange = millis();
        }

        // If the gesture state hasn't changed for 50ms, execute gesture logic
        unsigned long currentTime = millis();
        if ((currentTime - lastGestureStateChange) > stabilizationThreshold) {
          // Check if the state has changed from the last stabilized state (to ignore noise)
          if (gestureState != stabilizedGestureState) {
              stabilizedGestureState = gestureState;
              // Trigger the swipe once a gesture is detected
              if (stabilizedGestureState) {
                  controlCharacteristic.writeValue("SWIPE");
              }
          }
        }
      }

    }
    Serial.print("Disconnected from device: ");
    Serial.println(central.address());
  }
}