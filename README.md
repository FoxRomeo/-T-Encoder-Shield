# T-Encoder Shield V1.0 an Home Assistant (ESPHome)

> Die ältere Firmware `T-Encoder-Shield.ino` im Hauptverzeichnis (19200 Baud, Befehl `<index> r g b`) ist mit dieser ESPHome-Konfiguration **nicht** kompatibel. Für ESPHome die Firmware aus `ch552_firmware/` flashen.

## Wie das Shield aufgebaut ist
- Das Shield hat einen **eigenen Mikrocontroller (WCH CH552)**. Die Tasten und die LEDs hängen daran, nicht am ESP32.
- 2 Tasten: P1.4 und P3.2 (gegen GND).
- APA102-LEDs: SPI mit CLK = P1.7 und DATA = P1.5. Das Repo sendet 8 Frames, "7 LED" steht im Beispiel.
- Der CH552 spricht mit dem T-Encoder-ESP32 per UART (P3.0 RX, P3.1 TX). Auf ESP32-Seite sind das GPIO15 (RX) und GPIO4 (TX), 9600 Baud. Das stammt aus dem offiziellen Beispiel "T-Encoder linkage".
- Das Shield hat zusätzlich USB (HID). Das wird hier nicht gebraucht.

Also braucht es zwei Firmwares: eine für den CH552 (Tasten melden, LEDs ansteuern) und eine für den ESP32 (ESPHome, Verbindung zu Home Assistant).

## Protokoll (ASCII-Zeilen)
| Richtung | Zeile | Bedeutung |
|---|---|---|
| CH552 → ESP32 | `K10` | Tastenzustand (Taste 1, Taste 2), bei Änderung und alle 2 s |
| CH552 → ESP32 | `R` | CH552 wurde gestartet, ESP32 sendet die LED-Farbe neu |
| ESP32 → CH552 | `A r g b` | alle LEDs (0..255) |
| ESP32 → CH552 | `L i r g b` | LED i (0..7) |
| ESP32 → CH552 | `B n` | APA102-Helligkeit 0..31 |

## Schritt 1: CH552 flashen
1. Arduino IDE, Boardverwalter-URL `https://raw.githubusercontent.com/DeqingSun/ch55xduino/ch55xduino/package_ch55xduino_mcs51_index.json`, Paket "CH55xDuino" installieren.
2. Board "CH552", Clock "16 MHz (internal)", USB Settings "Default CDC", Upload "USB".
3. Download-Modus (laut LilyGO): USB trennen, Schalter nach links, USB (Micro-USB am Shield) einstecken, hochladen. Danach USB trennen, Schalter zurück, wieder einstecken.
4. Alternativ die fertige `ch552_firmware.hex` mit WCHISPTool flashen.

## Schritt 2: ESP32 mit ESPHome
1. `secrets.yaml.example` nach `secrets.yaml` kopieren und ausfüllen.
2. `esphome run t-encoder-shield.yaml`. Der T-Encoder hat keinen USB-Chip, die erste Installation geht also nur mit dem T-U2T. Danach geht alles per OTA.
3. Home Assistant findet das Gerät automatisch. Es gibt `Shield Taste 1/2`, das Licht `Shield LEDs` und den Drehencoder des T-Encoders (siehe unten).

Einzelne LEDs setzt die Aktion `esphome.t_encoder_shield_led_set` mit `index`, `red`, `green`, `blue`.

## Drehencoder
Der Encoder sitzt direkt am ESP32 (Pins aus dem offiziellen T-Encoder-Repo): A = GPIO36, B = GPIO37, Taster = GPIO38 (aktiv low). In Home Assistant erscheinen:
- `Encoder Position`: zählender Sensor (2 Schritte pro Raste, wie in den LilyGO-Beispielen).
- `Encoder Drehung`: Event-Entität mit `clockwise` / `counterclockwise`, eine Meldung pro Raste. Das eignet sich gut für Automationen wie Lautstärke oder Helligkeit.
- `Encoder Taster`: Binary-Sensor.
Läuft die Zählrichtung falsch herum, tausche `pin_a` und `pin_b` in der YAML.

## LEDs und Buzzer des T-Encoders
- `Encoder LEDs`: RGB-Licht für die WS2812-LEDs an GPIO25. Laut LilyGO-Beispiel `base_WS2812C` sind es 2 LEDs mit Farbreihenfolge GRB. Stimmen die Farben nicht, `rgb_order` in der YAML anpassen.
- Es gibt auch eine Board-Variante mit einzelnen RGB-LEDs an GPIO25/26/27 (aktiv low, Beispiel `base`). Dafür muss der Lichtblock umgebaut werden (siehe Kommentar in der YAML).
- Buzzer an GPIO19, passiv (die LilyGO-Beispiele erzeugen den Ton per PWM). Melodien spielt die Aktion `esphome.t_encoder_shield_play_rtttl` mit `song`, z. B. `beep:d=16,o=5,b=180:c6`.

## MQTT statt API
In der YAML den Block `api:` durch `mqtt: {broker: ..., username: ..., password: ...}` ersetzen. ESPHome meldet die Entitäten dann per MQTT-Discovery an Home Assistant.

## Stand der Prüfung
- Die CH552-Firmware lässt sich kompilieren (6987 Byte von 14336). Ihre Parser- und Tastenlogik habe ich mit Mock-Funktionen auf dem PC getestet.
- Die ESPHome-YAML besteht `esphome config` und `esphome compile` (ESPHome 2026.11.2, ohne Warnungen; RAM 25,8 %, Flash 50,3 %).
- **Nicht an echter Hardware getestet.**

## Offene Punkte
- Welche LED-Nummer wo sitzt, steht nicht in der Doku. Mit `led_set` durchprobieren.
- Ob das Shield seinen 5 V vom T-Encoder bekommt oder sein eigenes USB braucht, steht nicht in den Quellen. Bleibt die Beleuchtung dunkel, speise es über seinen Micro-USB.
- Welche LED-Variante (WS2812 oder einzelne RGB-LEDs) dein T-Encoder hat, ist nicht geprüft.
- GPIO36 bis 38 haben keine internen Pull-ups. Ich gehe davon aus, dass das Board externe hat, weil die LilyGO-Beispiele ohne zusätzliche Hardware laufen. Den Schaltplan habe ich nicht ausgewertet.
