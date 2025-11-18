#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "HX711.h"

// ---------- Konfigurasi Pin ----------
const int capPin = A0;              // Bacaan terus dari positif capacitor
LiquidCrystal_I2C lcd(0x27, 16, 2); // LCD 16x2 alamat 0x27

// Pin HX711
const int LOADCELL_DOUT_PIN = 4;  // DT
const int LOADCELL_SCK_PIN  = 5;  // SCK

HX711 scale;

float calibration_factor = 6352.9038;  // Ganti ikut hasil kalibrasi sebenar
float offset = 0.0;

// Variabel piezoelectric
int nilai_adc = 0;
float tegangan_adc = 0.0; 
float purata_offset_volt = 0.0;
float volt = 0.0;
float jumlah_volt = 0.0;
static bool selesai = false;
const float tekanan_threshold = 0.0020;  // 2 mV threshold

void setup() {
  Serial.begin(9600);
  
  // Setup LCD
  lcd.init();
  lcd.backlight();
  lcd.clear();
  
  // Setup HX711
  Serial.println("HX711 Scale System");
  scale.begin(LOADCELL_DOUT_PIN, LOADCELL_SCK_PIN);

  // Kalibrasi piezoelectric (ambil purata 20 bacaan sebagai offset)
  jumlah_volt = 0.0;
  for (int i = 0; i < 20; i++) {
    nilai_adc = analogRead(capPin);
    tegangan_adc = ((float)nilai_adc * 5.00) / 1023.0;
    jumlah_volt += tegangan_adc;
    delay(100);
  }
  purata_offset_volt = jumlah_volt / 20.0;
  selesai = true;
  
  // Kalibrasi HX711 - Offset / tare
  Serial.println("Remove all weight for tare...");
  delay(3000);
  scale.tare();
  offset = scale.get_units(10);
  Serial.print("Offset captured: ");
  Serial.println(offset);

  Serial.println("System Ready");
  
  // Tampilan awal di LCD
  lcd.setCursor(0, 0);
  lcd.print("volt: 0.0000");
  lcd.setCursor(0, 1);
  lcd.print("weight: 0.0");
}

void loop() {
  // ---------- BACA PIEZOELECTRIC ----------
  nilai_adc = analogRead(capPin);
  tegangan_adc = (float)nilai_adc * 5.0 / 1023.0;
  volt = tegangan_adc - purata_offset_volt;

  // ---------- PAPAR KE LCD ----------
  lcd.setCursor(0, 0);
  lcd.print("volt: ");

  // Kalau nilai negatif atau sangat kecil, tunjuk 0 pada LCD
  if (volt < 0.0 || volt < tekanan_threshold) {
    lcd.print("0.0000 V ");
  } else {
    lcd.print(volt, 4);
    lcd.print(" V ");
  }

  // ---------- BACA LOAD CELL ----------
  float raw = scale.get_units(10) - offset;
  float weight = raw / calibration_factor;
  if (weight < 0) weight = 0;

  // ---------- PAPAR BERAT DI LCD ----------
  lcd.setCursor(0, 1);
  lcd.print("weight: ");
  lcd.print(weight, 1);
  lcd.print("     ");

  // ---------- PAPAR DI SERIAL MONITOR ----------
  Serial.print("volt: ");
  Serial.print(volt, 4);
  Serial.print(" | LCD volt: ");
  if (volt < 0.0 || volt < tekanan_threshold) {
    Serial.print("0");
  } else {
    Serial.print(volt, 4);
  }
  Serial.print(" | weight: ");
  Serial.print(weight, 2);
  Serial.println(" kg");

  delay(500);
}