#include <WiFi.h>
#include <HTTPClient.h>
#include <ESP32Servo.h>
#include <ArduinoJson.h>
#include <Arduino.h>

// Replace with your network credentials
const char* ssid = "YOUR_WIFI_NAME";
const char* password = "YOUR_WIFI_PASSWORD";

// Server URLs
const char* serverServoMotor1 = "https://thrombocizer.vercel.app/api/servo1/status";
const char* stopServoMotor1 = "https://thrombocizer.vercel.app/api/servo1/stop";
const char* serverServoMotor2 = "https://thrombocizer.vercel.app/api/servo2/status";
const char* stopServoMotor2 = "https://thrombocizer.vercel.app/api/servo2/stop";

Servo servo1;
Servo servo2;
int pos1 = 0;
int pos2 = 0;
int servoPin1 = 22;
int servoPin2 = 19;
int pushBtn = 21;
bool isForceStop = false;
int initialServoPosition1 = 90;
int initialServoPosition2 = 90;

void setup() {
  Serial.begin(115200);

  pinMode(pushBtn, INPUT);

  servo1.attach(servoPin1, 500, 2400);
  servo2.attach(servoPin2, 500, 2400);

  // Connect to Wi-Fi
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.print(".");
  }
  Serial.println("\nConnected to WiFi");
}

void loop() {
  if (WiFi.status() == WL_CONNECTED) {
    servo1.write(initialServoPosition1);
    servo2.write(initialServoPosition2);

    controlServoMotor(servo1, serverServoMotor1, stopServoMotor1, initialServoPosition1);
    controlServoMotor(servo2, serverServoMotor2, stopServoMotor2, initialServoPosition2);
  } else {
    Serial.println("WiFi Disconnected");
  }

  delay(1000);
}

void pushBtnPressed() {
  if (digitalRead(pushBtn) == 1) {
    isForceStop = true;
  }
}

void stopServo(const char* stopServoMotor) {
  HTTPClient http;
  http.begin(stopServoMotor);
  int httpResponseCode = http.GET();

  if (httpResponseCode > 0) {
    String response = http.getString();
    Serial.println("HTTP Response code: " + String(httpResponseCode));
    Serial.println("Response: " + response);
  } else {
    Serial.println("Error on sending GET: " + String(httpResponseCode));
  }

  http.end();  // Free resources
}

void controlServoMotor(Servo &servo, const char* serverServoMotor, const char* stopServoMotor, int initialServoPosition) {
  HTTPClient http;
  http.begin(serverServoMotor);
  int httpResponseCode = http.GET();

  if (httpResponseCode > 0) {
    String response = http.getString();
    Serial.println("HTTP Response code: " + String(httpResponseCode));
    Serial.println("Response: " + response); // response in JSON

    // Parse JSON response
    StaticJsonDocument<200> doc;
    DeserializationError error = deserializeJson(doc, response);

    if (!error) {
      String status = doc["status"];
      int initial = doc["initial"];
      int finalPos = doc["final"];
      int servoDelay = doc["delay"];
      int reps = doc["reps"];

      if (status == "ON") {
        for (int i = 0; i < reps; i++) {
          for (int pos = initialServoPosition; pos >= initial; pos -= 1) {
            pushBtnPressed();
            servo.write(pos);
            if (isForceStop) {
              servo.write(initialServoPosition);
              isForceStop = false;
              break;
            }
            delay(servoDelay);
          }

          for (int pos = initial; pos <= initialServoPosition; pos += 1) {
            pushBtnPressed();
            servo.write(pos);
            if (isForceStop) {
              servo.write(initialServoPosition);
              isForceStop = false;
              break;
            }
            delay(servoDelay);
          }

          if (isForceStop) {
            servo.write(initialServoPosition);
            isForceStop = false;
            break;
          }

          for (int pos = initialServoPosition; pos <= finalPos; pos += 1) {
            pushBtnPressed();
            servo.write(pos);
            if (isForceStop) {
              servo.write(initialServoPosition);
              isForceStop = false;
              break;
            }
            delay(servoDelay);
          }

          if (isForceStop) {
            servo.write(initialServoPosition);
            isForceStop = false;
            break;
          }

          for (int pos = finalPos; pos >= initialServoPosition; pos -= 1) {
            pushBtnPressed();
            servo.write(pos);
            if (isForceStop) {
              servo.write(initialServoPosition);
              isForceStop = false;
              break;
            }
            delay(servoDelay);
          }
          if (isForceStop) {
            servo.write(initialServoPosition);
            isForceStop = false;
            break;
          }
        }
        stopServo(stopServoMotor);
      }
    } else {
      Serial.println("Failed to parse JSON");
    }
  } else {
    Serial.println("Error on sending GET: " + String(httpResponseCode));
  }

  http.end();  // Free resources
}
