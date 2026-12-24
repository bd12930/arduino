// 1. Paste your 3 Blynk credentials from blynk.cloud here (MUST stay at the top)
#define BLYNK_TEMPLATE_ID "TMPL6th3aLRYz"
#define BLYNK_TEMPLATE_NAME "New Template"
#define BLYNK_AUTH_TOKEN "slsuFzezBNQIUoW6Gg55yI-SepHyylSO"
 
#define BLYNK_PRINT Serial

#include <WiFiS3.h>
#include <BlynkSimpleWifi.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>
#include "Arduino_LED_Matrix.h"

// Your router Wi-Fi credentials (2.4 GHz)
char ssid[] = "niceone";
char pass[] = "nice1nice1"; // <-- Replace with your niceone password

// DHT22 setup on Digital Pin 4 (change DHT22 to DHT11 if using a blue DHT11)
#define DHTPIN 4
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

ArduinoLEDMatrix matrix;
LiquidCrystal_I2C lcd(0x27, 16, 2);

String currentEmoji = "Happy";
String bannerText   = "Online & Ready! ";
int scrollPos       = 0;
unsigned long lastScroll     = 0;
unsigned long lastSensorSend = 0;

uint8_t customHeart[8][12] = {
  {0,0,1,1,0,0,0,0,1,1,0,0},
  {0,1,1,1,1,0,0,1,1,1,1,0},
  {1,1,1,1,1,1,1,1,1,1,1,1},
  {1,1,1,1,1,1,1,1,1,1,1,1},
  {0,1,1,1,1,1,1,1,1,1,1,0},
  {0,0,1,1,1,1,1,1,1,1,0,0},
  {0,0,0,1,1,1,1,1,0,0,0,0},
  {0,0,0,0,1,1,1,0,0,0,0,0}
};

void setMatrixEmoji(int index) {
  switch (index) {
    case 0: currentEmoji = "Happy"; matrix.loadFrame(LEDMATRIX_EMOJI_HAPPY); break;
    case 1: currentEmoji = "Smile"; matrix.loadFrame(LEDMATRIX_EMOJI_BASIC); break;
    case 2: currentEmoji = "Sad";   matrix.loadFrame(LEDMATRIX_EMOJI_SAD); break;
    case 3: currentEmoji = "Heart"; matrix.renderBitmap(customHeart, 8, 12); break;
    case 4: currentEmoji = "Like";  matrix.loadFrame(LEDMATRIX_LIKE); break;
    case 5: currentEmoji = "Music"; matrix.loadFrame(LEDMATRIX_MUSIC_NOTE); break;
  }
  updateLcdHeader();
}

void updateLcdHeader() {
  lcd.setCursor(0, 0);
  String status = Blynk.connected() ? "Cloud:ON " : "WiFi OK  ";
  String line1 = status + currentEmoji + "       ";
  lcd.print(line1.substring(0, 16));
}

void updateLcdBanner() {
  if (bannerText.length() <= 16) {
    lcd.setCursor(0, 1);
    String padded = bannerText + "                ";
    lcd.print(padded.substring(0, 16));
  } else if (millis() - lastScroll >= 350) {
    lastScroll = millis();
    String loopStr = bannerText + "   " + bannerText;
    lcd.setCursor(0, 1);
    lcd.print(loopStr.substring(scrollPos, scrollPos + 16));
    scrollPos++;
    if (scrollPos >= (int)bannerText.length() + 3) scrollPos = 0;
  }
}

void sendDhtData() {
  // DHT22 requires at least 2 seconds between readings
  if (millis() - lastSensorSend < 2500) return;
  lastSensorSend = millis();

  float hum  = dht.readHumidity();
  float temp = dht.readTemperature();

  if (isnan(hum) || isnan(temp)) {
    Serial.println("Failed to read from DHT sensor!");
    return;
  }

  Serial.print("Temp: ");
  Serial.print(temp, 1);
  Serial.print(" C | Hum: ");
  Serial.print(hum, 1);
  Serial.println(" %");

  if (Blynk.connected()) {
    Blynk.virtualWrite(V2, temp);
    Blynk.virtualWrite(V3, hum);
  }
}

BLYNK_WRITE(V0) { setMatrixEmoji(param.asInt()); }

BLYNK_WRITE(V1) {
  String newText = param.asStr();
  if (newText.length() > 0) {
    bannerText = newText;
    scrollPos = 0;
  }
}

BLYNK_CONNECTED() {
  Blynk.syncVirtual(V0, V1);
  updateLcdHeader();
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  dht.begin();
  matrix.begin();
  setMatrixEmoji(0);

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("1. Joining WiFi ");
  lcd.setCursor(0, 1);
  lcd.print(ssid);

  WiFi.begin(ssid, pass);
  int tries = 0;
  while (WiFi.status() != WL_CONNECTED && tries < 30) {
    delay(500);
    tries++;
  }

  while (WiFi.localIP() == IPAddress(0, 0, 0, 0)) delay(200);

  lcd.setCursor(0, 0);
  lcd.print("2. Blynk Auth...");
  Blynk.config(BLYNK_AUTH_TOKEN, "blynk.cloud", 80);
  Blynk.connect(10000);
  updateLcdHeader();
}

void loop() {
  Blynk.run();
  updateLcdBanner();
  sendDhtData();
}
