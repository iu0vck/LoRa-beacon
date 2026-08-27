/*
 * Beacon LoRa - Lorenzo IU0VCK - IU0VCKgmail.com
 */

#include <SPI.h>
#include <LoRa.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include "esp_sleep.h"

// SX1278
#define LORA_SCK   4
#define LORA_MISO  5
#define LORA_MOSI  6
#define LORA_NSS   7
#define LORA_RST   3
#define LORA_DIO0  2

// def pin
#define ADC_PANEL_PIN   0
#define ADC_BATT_PIN    1
#define DS18B20_PIN     8

#define LORA_FREQ   434215000UL   // 434,215MHz
#define TX_POWER    10            // dBm ca. 10mW

#define SLEEP_MINUTES   10
#define uS_TO_S_FACTOR  1000000ULL

//ADC
#define ADC_VREF          3.3
#define ADC_RESOLUTION    4095.0

#define PANEL_DIVIDER_RATIO   1.0

#define BATT_DIVIDER_RATIO    2.0  

#define ADC_SAMPLES   16   // letture 

OneWire oneWire(DS18B20_PIN);
DallasTemperature ds18b20(&oneWire);

// letture + media
float readAdcVoltageAveraged(int pin, int samples) {
  uint32_t sum = 0;
  for (int i = 0; i < samples; i++) {
    sum += analogRead(pin);
    delay(2);
  }
  float avgRaw = (float)sum / samples;
  float voltage = (avgRaw / ADC_RESOLUTION) * ADC_VREF;
  return voltage;
}

float readPanelVoltage() {
  float vPin = readAdcVoltageAveraged(ADC_PANEL_PIN, ADC_SAMPLES);
  return vPin * PANEL_DIVIDER_RATIO;
}

float readBatteryVoltage() {
  float vPin = readAdcVoltageAveraged(ADC_BATT_PIN, ADC_SAMPLES);
  return vPin * BATT_DIVIDER_RATIO;
}

float readTemperature() {
  ds18b20.requestTemperatures();
  float tempC = ds18b20.getTempCByIndex(0);
  if (tempC == DEVICE_DISCONNECTED_C) {
    Serial.println("Errore DS18B20");
    tempC = -127.0;
  }
  return tempC;
}

String formatValue(float value) {
  char buf[10];
  dtostrf(value, 0, 1, buf); // solo il primo decimale
  return String(buf);
}

bool initLoRa() {
  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_NSS);
  LoRa.setPins(LORA_NSS, LORA_RST, LORA_DIO0);

  if (!LoRa.begin(LORA_FREQ)) {
    return false;
  }

  LoRa.setTxPower(TX_POWER, PA_OUTPUT_PA_BOOST_PIN);
  LoRa.setSpreadingFactor(7);
  LoRa.setSignalBandwidth(125E3);
  LoRa.setCodingRate4(5);

  return true;
}

void sendPayload(String payload) {
  Serial.print("TX:");
  Serial.println(payload);

  LoRa.beginPacket();
  LoRa.print(payload);
  LoRa.endPacket();
}

void goToSleep() {
  Serial.println("deep sleep...");
  Serial.flush();
  esp_sleep_enable_timer_wakeup(SLEEP_MINUTES * 60ULL * uS_TO_S_FACTOR);
  esp_deep_sleep_start();
}


void setup() {
  Serial.begin(115200);
  delay(200);


  ds18b20.begin();

  if (!initLoRa()) {
    Serial.println("Errore SX1278");
    goToSleep();
    return;
  }

  // letture sensori
  float vPanel = readPanelVoltage();
  float vBatt  = readBatteryVoltage();
  float temp   = readTemperature();

  Serial.printf("pannello: %.2f V\n", vPanel);
  Serial.printf("Batteria: %.2f V\n", vBatt);
  Serial.printf("Temp: %.2f C\n", temp);

  // P(voltaggio pannello),B(voltaggio batteria),C(temperatura in gradi c)
  String payload = "P" + formatValue(vPanel) +
                    ",B" + formatValue(vBatt) +
                    ",C" + formatValue(temp);

  sendPayload(payload);

  delay(100);

  goToSleep();
}

void loop() {
  // mai raggiunto. deep sleep 
}
