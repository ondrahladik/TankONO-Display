# TankONO Display

Jednoduchý displej s aktuálními cenami paliv Tank ONO. Projekt běží na ESP8266 a zobrazuje ceny na LCD 16×2. Ceny získává přes Wi-Fi z API.

![Ukázka zobrazení cen na LCD](image.jpeg)

## Funkce

- Zobrazení cen dvou vybraných paliv na hlavní obrazovce.
- Zobrazení dalších dvou paliv na vedlejší obrazovce.
- Automatické stahování cen v nastavitelném intervalu.
- Ovládání LCD tlačítkem a nastavitelná doba podsvícení.
- Volitelný režim trvale zapnutého podsvícení.
- První připojení k Wi-Fi přes konfigurační síť `TankONO-Setup`.

## Nastavení

Hodnoty upravte v sekci `KONFIGURACE` na začátku souboru `TankONO-Display.ino`:

- `FETCH_INTERVAL_MINUTES` - interval stahování cen v minutách.
- `BACKLIGHT_DURATION_SECONDS` - doba podsvícení po stisku tlačítka.
- `SECONDARY_DISPLAY_DURATION_SECONDS` - doba zobrazení vedlejší obrazovky.
- `BACKLIGHT_ALWAYS_ON` - `true` ponechá podsvícení stále zapnuté, `false` ho po nastavené době vypne.
- `DISPLAY_ORDER` - pořadí paliv na hlavní a vedlejší obrazovce: `1` Natural95, `2` Natural95+, `3` Diesel, `4` Diesel+.

První dvě položky `DISPLAY_ORDER` patří hlavní obrazovce, další dvě vedlejší.

## Ovládání

- **Krátký stisk:** zapne podsvícení a zobrazí hlavní obrazovku.
- **Dlouhý stisk (3 sekundy):** zapne podsvícení a dočasně zobrazí vedlejší obrazovku. Poté se displej vrátí na hlavní.

Při prvním spuštění se zařízení přepne do režimu nastavení Wi-Fi. Připojte se k síti `TankONO-Setup` a zadejte údaje domácí Wi-Fi.

## Hardware

Projekt je připraven pro ESP8266, LCD 16×2 s I²C převodníkem a tlačítko. LCD používá adresu `0x27`; I²C je připojeno na `D2` (SDA) a `D1` (SCL), tlačítko na `D3`.

## Závislosti

Firmware používá knihovny ESP8266WiFi, ESP8266HTTPClient, WiFiManager, ArduinoJson, Wire a LiquidCrystal_I2C.
