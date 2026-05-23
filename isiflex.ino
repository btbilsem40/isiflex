#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_SHT4x.h>
#include <Wire.h>

#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT  64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
Adafruit_SHT4x sht4;

// Aktif LOW röle — LOW=açık, HIGH=kapalı
#define ROLE_PIN    D1
#define ROLE_AC     LOW
#define ROLE_KAPAT  HIGH

const float HEDEF      = 30.0;
const unsigned long ARALIK = 2000;                  

bool isitiyor   = false;
unsigned long sonOk = 0;
float sicaklik  = 0;
float nem       = 0;
int hataCount   = 0;

void gosterHata() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.setCursor(0, 20);
  display.println("  SENSOR HATASI!");
  display.setCursor(0, 35);
  display.println("  Baglantiyi Bak");
  display.display();
}

void gosterEkran() {
  display.clearDisplay();
  display.setTextColor(WHITE);

  display.setTextSize(1);
  display.setCursor(10, 0);
  display.println("--- ISIFLEX V1 ---");

  display.setCursor(0, 15);
  display.setTextSize(2);
  display.print(sicaklik, 1);
  display.print(" C");

  display.setTextSize(1);
  display.setCursor(0, 38);
  display.print("Nem: %");
  display.print((int)nem);

  display.setCursor(70, 38);
  display.print("Set: ");
  display.print((int)HEDEF);
  display.print("C");

  if (isitiyor) {
    display.fillRect(0, 50, 128, 14, WHITE);
    display.setTextColor(BLACK);
    display.setCursor(15, 53);
    display.print(">> ISITIYOR <<");
  } else {
    display.setTextColor(WHITE);
    display.drawRect(0, 50, 128, 14, WHITE);
    display.setCursor(15, 53);
    display.print("   BEKLEMEDE  ");
  }

  display.display();
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Wire.begin();

  // Röle pini — başlangıçta kapalı
  pinMode(ROLE_PIN, OUTPUT);
  digitalWrite(ROLE_PIN, ROLE_KAPAT);
  Serial.println("Role hazir.");

  if (!sht4.begin()) {
    Serial.println("HATA: SHT4x bulunamadi!");
  } else {
    sht4.setPrecision(SHT4X_HIGH_PRECISION);
    Serial.println("SHT4x hazir.");
  }

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3D)) {
    Serial.println("HATA: OLED bulunamadi!");
  } else {
    Serial.println("OLED hazir.");
    display.clearDisplay();
    display.setTextColor(WHITE);
    display.setTextSize(1);
    display.setCursor(15, 20);
    display.println("ISIFLEX SISTEMI");
    display.setCursor(20, 36);
    display.println("Baslatiliyor...");
    display.display();
  }

  delay(2000);
}

void loop() {
  if (millis() - sonOk < ARALIK) return;
  sonOk = millis();

  sensors_event_t hum, temp;
  sht4.getEvent(&hum, &temp);

  float yeniT = temp.temperature;
  float yeniH = hum.relative_humidity;

  if (isnan(yeniT) || isnan(yeniH) || yeniT == 0) {
    hataCount++;
    Serial.println("Sensor okunamiyor!");
    if (hataCount >= 3) {
      digitalWrite(ROLE_PIN, ROLE_KAPAT);
      isitiyor = false;
      gosterHata();
    }
    return;
  }

  hataCount = 0;
  sicaklik  = yeniT;
  nem       = yeniH;

  if (sicaklik < (HEDEF - HISTEREZIS)) {
    digitalWrite(ROLE_PIN, ROLE_AC);
    isitiyor = true;
  } else if (sicaklik > (HEDEF + HISTEREZIS)) {
    digitalWrite(ROLE_PIN, ROLE_KAPAT);
    isitiyor = false;
  }

  Serial.printf("T: %.1f C | H: %.1f%% | %s\n",
    sicaklik, nem, isitiyor ? "ISITIYOR" : "BEKLEMEDE");

  gosterEkran();
}