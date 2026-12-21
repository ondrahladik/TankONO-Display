
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClientSecure.h>
#include <WiFiManager.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// KONFIGURACE POŘADÍ PALIV
// 1 = Natural95
// 2 = Natural95+
// 3 = Diesel
// 4 = Diesel+

// První dvě hodnoty = hlavní obrazovka
// Druhé dvě hodnoty = vedlejší obrazovka

const uint8_t DISPLAY_ORDER[4] = {
  3,  // Hlavní řádek 1: Diesel
  4,  // Hlavní řádek 2: Diesel+
  1,  // Vedlejší řádek 1: Natural95
  2   // Vedlejší řádek 2: Natural95+
};
// API Tank ONO
const char* API_URL =
  "https://api.ok1kky.cz/prices/tank_ono.php";

// Interval stahování cen v minutách
const unsigned long FETCH_INTERVAL_MINUTES = 30UL;

// Doba podsvícení po stisku tlačítka v sekundách
const unsigned long BACKLIGHT_DURATION_SECONDS = 30UL;

// Doba zobrazení vedlejší obrazovky v sekundách
const unsigned long SECONDARY_DISPLAY_DURATION_SECONDS = 30UL;

// true = podsvícení stále zapnuté
bool BACKLIGHT_ALWAYS_ON = false;

// Převod na milisekundy pro časovače
const unsigned long FETCH_INTERVAL = FETCH_INTERVAL_MINUTES * 60UL * 1000UL;
const unsigned long BACKLIGHT_DURATION = BACKLIGHT_DURATION_SECONDS * 1000UL;
const unsigned long SECONDARY_DISPLAY_DURATION = SECONDARY_DISPLAY_DURATION_SECONDS * 1000UL;

// Doba dlouhého stisku tlačítka
const unsigned long LONG_PRESS_DURATION =
  3UL * 1000UL;

// Tlačítko na D3 (GPIO0)
#define BUTTON_PIN D3

// LCD 16x2
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Čas poslední aktualizace
unsigned long lastFetch = 0;
bool backlightOn = false;

unsigned long backlightUntil = 0;

// Režim zobrazení vedlejší obrazovky
bool secondaryMode = false;

unsigned long secondaryModeUntil = 0;
int lastButtonReading = HIGH;
int stableButtonState = HIGH;
unsigned long lastDebounceTime = 0;
unsigned long buttonPressStarted = 0;
const unsigned long DEBOUNCE_DELAY = 50;

bool longPressHandled = false;
String benzin = "--.--";
String benzinPlus = "--.--";

String diesel = "--.--";
String dieselPlus = "--.--";

String timestamp = "";

bool dataAvailable = false;

void showStatus(const char* title, const char* detail) {
  char line[17];
  lcd.clear();

  uint8_t titleLength = strlen(title);
  uint8_t titleStart = titleLength < 16 ? (16 - titleLength) / 2 : 0;
  lcd.setCursor(titleStart, 0);
  lcd.print(title);

  memset(line, ' ', 16);
  line[16] = '\0';
  uint8_t detailLength = strlen(detail);
  if (detailLength > 16) detailLength = 16;
  uint8_t detailStart = detailLength < 16 ? (16 - detailLength) / 2 : 0;
  memcpy(line + detailStart, detail, detailLength);
  lcd.setCursor(0, 1);
  lcd.print(line);
}

String getFuelName(uint8_t fuel) {

  switch (fuel) {

    case 1:
      return "Natural95";
    case 2:
      return "Natural95+";
    case 3:
      return "Diesel";
    case 4:
      return "Diesel+";
    default:
      return "Unknown";

  }

}
String getFuelPrice(uint8_t fuel) {

  switch (fuel) {

    case 1:
      return benzin;
    case 2:
      return benzinPlus;
    case 3:
      return diesel;
    case 4:
      return dieselPlus;
    default:
      return "--.--";

  }

}
void displayRow(uint8_t row, String label, String price) {

  char buffer[17];
  memset(buffer, ' ', 16);
  buffer[16] = '\0';
  for (uint8_t i = 0; i < label.length() && i < 11; i++) {
    buffer[i] = label[i];
  }
  if (price.length() == 5) {

    for (uint8_t i = 0; i < 5; i++) {
      buffer[11 + i] = price[i];
    }

  }

  lcd.setCursor(0, row);
  lcd.print(buffer);

}
void updateDisplay() {
  uint8_t firstIndex = secondaryMode ? 2 : 0;
  uint8_t fuel1 = DISPLAY_ORDER[firstIndex];
  uint8_t fuel2 = DISPLAY_ORDER[firstIndex + 1];

  displayRow(
    0,
    getFuelName(fuel1),
    getFuelPrice(fuel1)
  );

  displayRow(
    1,
    getFuelName(fuel2),
    getFuelPrice(fuel2)
  );

}
void turnBacklightOn() {

  lcd.backlight();

  backlightOn = true;

  backlightUntil = millis() + BACKLIGHT_DURATION;

}
void showSecondary() {

  Serial.println("Prepnuti na vedlejsi obrazovku");
  secondaryMode = true;

  secondaryModeUntil = millis() + SECONDARY_DISPLAY_DURATION;
  turnBacklightOn();
  updateDisplay();

}
void handleButton() {

  int reading = digitalRead(BUTTON_PIN);
  if (reading != lastButtonReading) {

    lastDebounceTime = millis();

  }
  if (millis() - lastDebounceTime > DEBOUNCE_DELAY) {

    if (reading != stableButtonState) {

      stableButtonState = reading;
      if (stableButtonState == LOW) {

        buttonPressStarted = millis();

        longPressHandled = false;

      }
      else {
        if (!longPressHandled) {

          Serial.println("Podsviceni LCD zapnuto");

          turnBacklightOn();
          secondaryMode = false;
          updateDisplay();

        }

      }

    }

  }

  lastButtonReading = reading;
  if (stableButtonState == LOW &&
      !longPressHandled &&
      millis() - buttonPressStarted >= LONG_PRESS_DURATION) {

    longPressHandled = true;

    Serial.println("Dlouhy stisk");
    showSecondary();

  }

}
void handleDisplayTimeout() {
  if (secondaryMode &&
      (long)(millis() - secondaryModeUntil) >= 0) {

    Serial.println("Navrat na hlavni obrazovku");

    secondaryMode = false;
    updateDisplay();

  }
  if (!BACKLIGHT_ALWAYS_ON &&
      backlightOn &&
      (long)(millis() - backlightUntil) >= 0) {

    lcd.noBacklight();

    backlightOn = false;

    Serial.println("Podsviceni LCD vypnuto");

  }

}
bool connectWiFi() {

  if (WiFi.status() == WL_CONNECTED) {
    return true;
  }

  WiFiManager wm;

  // Timeout konfiguračního portálu (3 minuty)
  wm.setConfigPortalTimeout(180);

  const char* apName = "TankONO-Setup";
  wm.setAPCallback([](WiFiManager*) {
    Serial.println("Konfiguracni AP je aktivni");
    showStatus("AKTIVNI AP", "TankONO-Setup");
  });

  Serial.println();
  Serial.println("Spoustim WiFiManager...");

  showStatus("PRIPOJUJI WIFI", "Cekejte prosim");

  bool connected = wm.autoConnect(apName);

  if (!connected) {

    Serial.println("WiFi pripojeni selhalo!");

    showStatus("WIFI CHYBA", "Restart zarizeni");

    delay(2000);

    ESP.restart();

    return false;

  }

  Serial.println("WiFi pripojeno!");

  Serial.print("IP adresa: ");
  Serial.println(WiFi.localIP());

  showStatus("WIFI PRIPOJENO", "Spojeni navazano");

  delay(1500);

  return true;

}
bool fetchPrices() {

  if (WiFi.status() != WL_CONNECTED) {

    Serial.println("WiFi neni pripojena!");

    return false;

  }

  WiFiClientSecure client;

  client.setInsecure();

  HTTPClient http;

  http.setTimeout(15000);

  if (!http.begin(client, API_URL)) {

    Serial.println("HTTP begin failed");

    return false;

  }

  int httpCode = http.GET();

  if (httpCode != HTTP_CODE_OK) {

    Serial.printf("HTTP chyba: %d\n", httpCode);

    http.end();

    return false;

  }

  String payload = http.getString();

  http.end();

  StaticJsonDocument<512> doc;

  DeserializationError error =
    deserializeJson(doc, payload);

  if (error) {

    Serial.print("JSON chyba: ");
    Serial.println(error.c_str());

    return false;

  }
  if (!doc["success"].as<bool>()) {

    Serial.println("API success=false");

    return false;

  }

  JsonObject data = doc["data"];

  if (data.isNull()) {

    Serial.println("Chybi data!");

    return false;

  }
  String newBenzin =
    data["benzin"].as<String>();

  String newBenzinPlus =
    data["benzin_plus"].as<String>();

  String newDiesel =
    data["diesel"].as<String>();

  String newDieselPlus =
    data["diesel_plus"].as<String>();

  String newTimestamp =
    data["timestamp"].as<String>();
  if (newBenzin.length() != 5 ||
      newBenzinPlus.length() != 5 ||
      newDiesel.length() != 5 ||
      newDieselPlus.length() != 5) {

    Serial.println("Neplatny format ceny!");

    return false;

  }
  benzin = newBenzin;
  benzinPlus = newBenzinPlus;

  diesel = newDiesel;
  dieselPlus = newDieselPlus;

  timestamp = newTimestamp;

  dataAvailable = true;
  Serial.println();
  
  Serial.println("----------------------");
  Serial.println("Ceny TankONO");

  Serial.println();
  Serial.println("Natural95: " + benzin + " Natural95+ " + benzinPlus);
  Serial.println("Diesel:    " + diesel + " Diesel+    " + dieselPlus);

  Serial.println();
  Serial.println("Aktualizace: " + timestamp);
  Serial.println("----------------------");
  
  Serial.println();
  updateDisplay();

  return true;

}
void setup() {

  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  Wire.begin(D2, D1);
  lcd.init();
  lcd.backlight();

  backlightOn = true;

  showStatus("VITEJTE", "TankONO Display");

  delay(4000);
  connectWiFi();
  bool success = fetchPrices();

  if (!success) {
    updateDisplay();
  }
  lcd.backlight();

  backlightOn = true;
  backlightUntil = millis() + BACKLIGHT_DURATION;

  secondaryMode = false;
  lastFetch = millis();

}
void loop() {
  handleButton();
  handleDisplayTimeout();
  if (WiFi.status() != WL_CONNECTED) {

    Serial.println("WiFi odpojena!");

    connectWiFi();
    fetchPrices();

    lastFetch = millis();

  }
  if (millis() - lastFetch >= FETCH_INTERVAL) {

    lastFetch = millis();

    fetchPrices();

  }

  delay(20);

}
