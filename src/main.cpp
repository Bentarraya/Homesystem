#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>
#include "SeaDog4sz.h"
#include "Org_01.h"

// Definisikan ukuran OLED
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDR 0x3C

// Definisikan pin
#define DHTPIN 4          // Pin data DHT22
#define DHTTYPE DHT22     // Tipe sensor DHT
#define RELAY1_PIN 15     // Relay 1
#define RELAY2_PIN 16     // Relay 2
#define RELAY3_PIN 17     // Relay 3
#define BUTTON1_PIN 18    // Pushbutton 1
#define BUTTON2_PIN 19    // Pushbutton 2
#define BUTTON3_PIN 33    // Pushbutton 3

// Inisialisasi objek
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
DHT dht(DHTPIN, DHTTYPE);

// Variabel untuk menyimpan status
bool relay1State = false;
bool relay2State = false;
bool relay3State = false;

// Variabel untuk debouncing
unsigned long lastDebounceTime1 = 0;
unsigned long lastDebounceTime2 = 0;
unsigned long lastDebounceTime3 = 0;
unsigned long debounceDelay = 50;

// Variabel untuk pembacaan sensor
float temperature = 0;
float humidity = 0;
unsigned long lastReadTime = 0;
const unsigned long readInterval = 2000; // Baca sensor setiap 2 detik

// Data bitmap dari kode yang diberikan
static const unsigned char PROGMEM image_Space1_bits[] = {0x1f,0xff,0xff,0xff,0xff,0xff,0xff,0xfe,0x00,0x60,0x00,0x00,0x00,0x00,0x00,0x00,0x01,0x00,0xc0,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x80,0xc0,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x80,0xc0,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x80,0xc0,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x80,0xc0,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x80,0xc0,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x80,0xc0,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x80,0xc0,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x80,0xc0,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x80,0xc0,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x80,0xc0,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x80,0xc0,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x80,0xc0,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x80,0xe0,0x00,0x00,0x00,0x00,0x00,0x00,0x01,0x80,0x7f,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0x00,0x3f,0xff,0xff,0xff,0xff,0xff,0xff,0xfe,0x00};

static const unsigned char PROGMEM image_Temp_bits[] = {0x10,0x00,0x29,0x00,0x2a,0x80,0x29,0x00,0x28,0x00,0x28,0x00,0x44,0x00,0x82,0x00,0x82,0x00,0x44,0x00,0x38,0x00};

static const unsigned char PROGMEM image_degreeC_bits[] = {0x40,0xa0,0x4e,0x10,0x10,0x10,0x0e};

static const unsigned char PROGMEM image_percent_bits[] = {0xc6,0xcc,0x18,0x30,0x66,0xc6};

static const unsigned char PROGMEM image_wind_bits[] = {0x0c,0x00,0x12,0x80,0x02,0x40,0xfc,0x80,0x00,0x00,0xfb,0x00,0x00,0x80,0x3c,0x40,0x02,0x80,0x04,0x00};

static const unsigned char PROGMEM image_LampuOn1_bits[] = {0x21,0x00,0x00,0x00,0x9e,0x40,0x33,0x00,0x21,0x00,0xa1,0x40,0x33,0x00,0x1e,0x00,0x0c,0x00,0x00,0x00,0x0c,0x00};

static const unsigned char PROGMEM image_LampuOff2_bits[] = {0x00,0x00,0x00,0x00,0x1e,0x00,0x33,0x00,0x21,0x00,0x21,0x00,0x33,0x00,0x1e,0x00,0x0c,0x00,0x00,0x00,0x0c,0x00};

// Deklarasi fungsi (prototype)
void readSensor();
void checkButtons();
void updateDisplay();

void setup() {
  Serial.begin(115200);
  
  // Inisialisasi pin relay sebagai OUTPUT
  pinMode(RELAY1_PIN, OUTPUT);
  pinMode(RELAY2_PIN, OUTPUT);
  pinMode(RELAY3_PIN, OUTPUT);
  
  // Set relay ke OFF (LOW) saat awal
  digitalWrite(RELAY1_PIN, LOW);
  digitalWrite(RELAY2_PIN, LOW);
  digitalWrite(RELAY3_PIN, LOW);
  
  // Inisialisasi pin button sebagai INPUT_PULLUP
  pinMode(BUTTON1_PIN, INPUT_PULLUP);
  pinMode(BUTTON2_PIN, INPUT_PULLUP);
  pinMode(BUTTON3_PIN, INPUT_PULLUP);
  
  // Inisialisasi DHT22
  dht.begin();
  
  // Inisialisasi OLED
  if(!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println(F("SSD1306 allocation failed"));
    for(;;);
  }
  
  display.clearDisplay();
  display.display();
  
  Serial.println("System Started");
}

void loop() {
  // Baca sensor DHT22 setiap interval tertentu
  if (millis() - lastReadTime > readInterval) {
    readSensor();
    lastReadTime = millis();
  }
  
  // Baca status button dengan debouncing
  checkButtons();
  
  // Update tampilan OLED
  updateDisplay();
  
  delay(50); // Small delay untuk stabilitas
}

void readSensor() {
  // Baca suhu dan kelembaban
  float newTemp = dht.readTemperature();
  float newHum = dht.readHumidity();
  
  // Cek apakah pembacaan berhasil
  if (!isnan(newTemp) && !isnan(newHum)) {
    temperature = newTemp;
    humidity = newHum;
    Serial.print("Suhu: ");
    Serial.print(temperature);
    Serial.print(" C, Kelembaban: ");
    Serial.print(humidity);
    Serial.println(" %");
  } else {
    Serial.println("Gagal membaca sensor DHT22!");
  }
}

void checkButtons() {
  // Button 1
  if (digitalRead(BUTTON1_PIN) == LOW) {
    if ((millis() - lastDebounceTime1) > debounceDelay) {
      relay1State = !relay1State;
      digitalWrite(RELAY1_PIN, relay1State ? HIGH : LOW);
      Serial.print("Relay 1: ");
      Serial.println(relay1State ? "ON" : "OFF");
      lastDebounceTime1 = millis();
    }
  }
  
  // Button 2
  if (digitalRead(BUTTON2_PIN) == LOW) {
    if ((millis() - lastDebounceTime2) > debounceDelay) {
      relay2State = !relay2State;
      digitalWrite(RELAY2_PIN, relay2State ? HIGH : LOW);
      Serial.print("Relay 2: ");
      Serial.println(relay2State ? "ON" : "OFF");
      lastDebounceTime2 = millis();
    }
  }
  
  // Button 3
  if (digitalRead(BUTTON3_PIN) == LOW) {
    if ((millis() - lastDebounceTime3) > debounceDelay) {
      relay3State = !relay3State;
      digitalWrite(RELAY3_PIN, relay3State ? HIGH : LOW);
      Serial.print("Relay 3: ");
      Serial.println(relay3State ? "ON" : "OFF");
      lastDebounceTime3 = millis();
    }
  }
}

void updateDisplay() {
  display.clearDisplay();
  
  // Gambar frame
  display.drawLine(126, 3, 126, 60, 1);
  display.drawLine(1, 3, 1, 59, 1);
  display.drawLine(4, 62, 124, 62, 1);
  display.drawLine(4, 1, 124, 1, 1);
  display.drawLine(1, 13, 126, 13, 1);
  display.drawLine(1, 60, 3, 62, 1);
  display.drawLine(3, 1, 1, 3, 1);
  display.drawLine(124, 1, 126, 3, 1);
  display.drawLine(126, 60, 124, 62, 1);
  
  // Judul
  display.setTextColor(1);
  display.setTextWrap(false);
  display.setFont(&SeaDog_rgEVB4pt7b);
  display.setCursor(16, 9);
  display.print("Home System");
  
  // Background frame
  display.drawBitmap(5, 20, image_Space1_bits, 65, 18, 1);
  display.drawBitmap(5, 37, image_Space1_bits, 65, 18, 1);
  
  // Icon suhu dan kelembaban
  display.drawBitmap(11, 23, image_Temp_bits, 9, 11, 1);
  display.drawBitmap(57, 24, image_degreeC_bits, 7, 7, 1);
  display.drawBitmap(58, 42, image_percent_bits, 7, 6, 1);
  display.drawBitmap(10, 40, image_wind_bits, 10, 10, 1);
  
  // Tampilkan nilai suhu
  display.setFont(&SeaDog_rgEVB4pt7b);
  display.setCursor(25, 30);
  display.print(temperature, 1); // 1 desimal
  // Tampilkan nilai kelembaban
  display.setCursor(25, 47);
  display.print(humidity, 1); // 1 desimal
  
  // Label lampu
  display.setFont(&Org_01);
  display.setCursor(75, 26);
  display.print("Lamp 1");
  display.setCursor(75, 39);
  display.print("Lamp 2");
  display.setCursor(75, 52);
  display.print("Lamp 3");
  
  // Tampilkan icon lampu berdasarkan status relay
  // Relay 1 - posisi (113, 19)
  if (relay1State) {
    display.drawBitmap(113, 19, image_LampuOn1_bits, 10, 11, 1);
  } else {
    display.drawBitmap(113, 19, image_LampuOff2_bits, 10, 11, 1);
  }
  
  // Relay 2 - posisi (113, 32)
  if (relay2State) {
    display.drawBitmap(113, 32, image_LampuOn1_bits, 10, 11, 1);
  } else {
    display.drawBitmap(113, 32, image_LampuOff2_bits, 10, 11, 1);
  }
  
  // Relay 3 - posisi (113, 45)
  if (relay3State) {
    display.drawBitmap(113, 45, image_LampuOn1_bits, 10, 11, 1);
  } else {
    display.drawBitmap(113, 45, image_LampuOff2_bits, 10, 11, 1);
  }
  
  display.display();
}