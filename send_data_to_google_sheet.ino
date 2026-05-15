// File: send_data_to_google_sheet.ino

#include <SPI.h>
#include <MFRC522.h>
#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266WiFiMulti.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClientSecureBearSSL.h>

#define RST_PIN 0     // D3 -> GPIO0
#define SS_PIN 2      // D4 -> GPIO2
#define BUZZER 4      // D2 -> GPIO4

MFRC522 mfrc522(SS_PIN, RST_PIN);
MFRC522::MIFARE_Key key;
ESP8266WiFiMulti WiFiMulti;
MFRC522::StatusCode status;

int blockNum = 2;
byte bufferLen = 18;
byte readBlockData[18];

String data2;
const String data1 = "https://script.google.com/macros/s/AKfycbz-vwbqFkXaTQ0Tla_sarKddJ9tCLMiu5SzRW5xVPa7I8RLITouVkhu8QNi2LkEJ0PZlg/exec?name=";

void setup() {
  Serial.begin(9600);
  Serial.println();
  Serial.println(F("[SETUP] Starting..."));

  for (uint8_t t = 4; t > 0; t--) {
    Serial.printf("[SETUP] WAIT %d...\n", t);
    delay(1000);
  }

  WiFi.mode(WIFI_STA);
  WiFiMulti.addAP("iot", "project12345");

  pinMode(BUZZER, OUTPUT);
  SPI.begin();
  mfrc522.PCD_Init();
}

void loop() {
  if (!mfrc522.PICC_IsNewCardPresent() || !mfrc522.PICC_ReadCardSerial()) {
    return;
  }

  Serial.println(F("\n[RFID] Reading data..."));
  ReadDataFromBlock(blockNum, readBlockData);

  Serial.print(F("[RFID] Block ")); Serial.print(blockNum); Serial.print(F(" Data: "));
  for (int j = 0; j < 16; j++) {
    Serial.write(readBlockData[j]);
  }
  Serial.println();

  for (int i = 0; i < 2; i++) {
    digitalWrite(BUZZER, HIGH);
    delay(200);
    digitalWrite(BUZZER, LOW);
    delay(200);
  }

  if (WiFiMulti.run() == WL_CONNECTED) {
    std::unique_ptr<BearSSL::WiFiClientSecure> client(new BearSSL::WiFiClientSecure);
    client->setInsecure();

    data2 = data1 + String((char*)readBlockData);
    data2.trim();
    Serial.println(F("[HTTP] Sending to:"));
    Serial.println(data2);

    HTTPClient https;
    if (https.begin(*client, data2)) {
      int httpCode = https.GET();

      if (httpCode > 0) {
        Serial.printf("[HTTP] Response code: %d\n", httpCode);
      } else {
        Serial.printf("[HTTP] GET failed: %s\n", https.errorToString(httpCode).c_str());
      }
      https.end();
    } else {
      Serial.println(F("[HTTP] Unable to connect"));
    }

    delay(1000);
  } else {
    Serial.println(F("[WiFi] Not connected"));
  }

  // Release the card to be ready for next scan
  mfrc522.PICC_HaltA();
  mfrc522.PCD_StopCrypto1();
}

void ReadDataFromBlock(int blockNum, byte readBlockData[]) {
  for (byte i = 0; i < 6; i++) {
    key.keyByte[i] = 0xFF;
  }

  status = mfrc522.PCD_Authenticate(MFRC522::PICC_CMD_MF_AUTH_KEY_A, blockNum, &key, &(mfrc522.uid));

  if (status != MFRC522::STATUS_OK) {
    Serial.print(F("[RFID] Authentication failed: "));
    Serial.println(mfrc522.GetStatusCodeName(status));
    return;
  }

  status = mfrc522.MIFARE_Read(blockNum, readBlockData, &bufferLen);
  if (status != MFRC522::STATUS_OK) {
    Serial.print(F("[RFID] Read failed: "));
    Serial.println(mfrc522.GetStatusCodeName(status));
  } else {
    Serial.println(F("[RFID] Read success"));
  }
}
