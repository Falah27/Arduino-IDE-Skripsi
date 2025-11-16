#include <Wire.h>
#include "MAX30105.h"
#include <Filters.h> 
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
MAX30105 particleSensor;

// Konfigurasi filter lowpass
float samplingFrequency = 100.0; // Frekuensi sampling (Hz)
float cutoffFrequency = 25.0;    // Frekuensi cutoff (Hz)
FilterOnePole lowpassFilter(LOWPASS, cutoffFrequency / samplingFrequency);

// Variabel untuk menyimpan nilai maksimum dan minimum
float peakAmplitude = 0.0;
float maxIRValue = -INFINITY;
float minIRValue = INFINITY;
String text;

unsigned long previousMillis = 0;
const unsigned long countdownInterval = 1000; 

void setup() {
  Wire.begin(23, 19);  
  Serial.begin(115200);  

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("Failed to initialize display.");
    while (1);
  }
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("Initializing...");
  display.display();

  if (particleSensor.begin(Wire, I2C_SPEED_FAST) == false) {
    Serial.println("MAX30102 was not found. Please check wiring/power.");
    display.clearDisplay();
    display.println("MAX30102 not found!");
    display.display();
    while (1);  
  }

  particleSensor.setup();  
  Serial.println("Starting data collection...");
  display.clearDisplay();
  display.println("Collecting data...");
  display.display();
}

void loop() {
  maxIRValue = -INFINITY;
  minIRValue = INFINITY;
  
  int sampleCount = 0;
  const int totalSamples = 500;  
  const int samplingRate = 10;     
  
  int countdown = 1000 / (1000 / 10); 

  while (sampleCount < totalSamples) {
    unsigned long currentMillis = millis();
    if (currentMillis - previousMillis >= countdownInterval && countdown > 0) {
      previousMillis = currentMillis;
      countdown--;

      display.clearDisplay();
      display.setCursor(0, 0);
      display.println("Collecting data...");
      display.setCursor(0, 16);
      display.print("Time left: ");
      display.print(countdown);
      display.println(" s");

      display.display();
    }

    long irValue = particleSensor.getIR();  
    float filteredValue = lowpassFilter.input((float)irValue); 

    if (filteredValue > maxIRValue) {
      maxIRValue = filteredValue; 
    }
    if (filteredValue < minIRValue) {
      minIRValue = filteredValue;
    }

     // Tampilkan data mentah, hasil filter, nilai maksimum dan minimum ke Serial Monitor
    Serial.print("Raw IR: ");
    Serial.print(irValue);
    Serial.print("\tFiltered IR: ");
    Serial.print(filteredValue);
    Serial.print("\tMax IR: ");
    Serial.print(maxIRValue);
    Serial.print("\tMin IR: ");
    Serial.println(minIRValue);

    delay(samplingRate);  
    sampleCount++;  
  }

  // Hitung Peak Amplitude setelah pengumpulan data selesai
  peakAmplitude = maxIRValue - minIRValue;
  float gluko_predict = 0.00101884 * peakAmplitude - 2.49556;

  if (gluko_predict < 70){
    text = "HIPOGLIKEMIA";
  }
  if (gluko_predict >= 70 && gluko_predict <= 180){
    text = "NORMAL";
  }
  if(gluko_predict > 180){
    text = "HIPERGLIKEMIA";
  }
  // Tampilkan hasil pada OLED
  display.clearDisplay();
  display.setCursor(0, 0);
  display.println("Data Collection Done!");
  display.setCursor(0, 21);
//  display.print("Kondisi:");
//  display.setCursor(0, 32);
  display.setTextSize(2);
  display.print(gluko_predict);
  display.setTextSize(1);
  display.print(" mg/dL");
  display.setTextSize(1);
  display.setCursor(0, 50);
  display.print("Kondisi: ");
  display.print(text);
//  display.setCursor(80, 48);
  display.display();

  while (1);  
}
