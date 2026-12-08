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
2. `esphome run t-encoder-shield.yaml`. Der T-Encoder hat keinen USB-Chip, die erste Installation geht also nur mit dem T-U2T. Danach geht alles per OTA. OTA ist mit dem `api_key` verschlüsselt, ein OTA-Passwort gibt es nicht. Ohne den Schlüssel geht nur noch das Flashen per T-U2T.
3. Home Assistant findet das Gerät automatisch. Es gibt `Shield Taste 1/2`, das Licht `Shield LEDs` und den Drehencoder des T-Encoders (siehe unten).

Einzelne LEDs setzt die Aktion `esphome.t_encoder_shield_led_set` mit `index`, `red`, `green`, `blue`.

### Shield-LEDs
Auf dem Shield sitzen 7 APA102-LEDs in einer Kette (CH552: Daten P1.5, Takt P1.7). Am Gerät getestet:

| `index` | LED im Schaltplan | Position |
|---|---|---|
| 0 | LED27 | unter der linken Taste |
| 1 | LED26 | unter der rechten Taste |
| 2 | LED4 | Reihe unter dem T-Encoder, unterste |
| 3 | LED5 | Reihe, 2. von unten |
| 4 | LED6 | Reihe, Mitte |
| 5 | LED7 | Reihe, 2. von oben |
| 6 | LED8 | Reihe, oberste |

Die Firmware sendet 8 Frames wie das LilyGO-Beispiel. Index 7 ist nicht bestückt.

GPIO13 und GPIO14 des ESP32 sind über 0-Ω-Widerstände (R11, R16) direkt auf Daten- und Taktleitung der LEDs gelegt, die Pegelwandler Q2/Q3 sind nicht bestückt. Diese beiden Pins in ESPHome nie als Ausgang verwenden, sonst treiben ESP32 und CH552 dieselbe Leitung.

## Drehencoder
Der Encoder sitzt direkt am ESP32 (Pins aus dem offiziellen T-Encoder-Repo): A = GPIO36, B = GPIO37, Taster = GPIO38 (aktiv low). In Home Assistant erscheinen:
- `Encoder Position`: zählender Sensor (2 Schritte pro Raste, wie in den LilyGO-Beispielen).
- `Encoder Drehung`: Event-Entität mit `clockwise` / `counterclockwise`, eine Meldung pro Raste. Das eignet sich gut für Automationen wie Lautstärke oder Helligkeit.
- `Encoder Taster`: Binary-Sensor.
Läuft die Zählrichtung falsch herum, tausche `pin_a` und `pin_b` in der YAML.

## LEDs und Buzzer des T-Encoders
- `Encoder LEDs`: RGB-Licht für beide WS2812-LEDs an GPIO25. Einzeln: `Encoder LED links` (links vom USB, Index 1) und `Encoder LED rechts` (rechts vom USB, Index 0).
- Laut LilyGO-Beispiel `base_WS2812C` haben die LEDs die Farbreihenfolge GRB (am Gerät bestätigt). In der YAML steht das unter `channel_colors`.
- Es gibt auch eine Board-Variante mit einzelnen RGB-LEDs an GPIO25/26/27 (aktiv low, Beispiel `base`). Dafür muss der Lichtblock umgebaut werden (siehe Kommentar in der YAML).
- Buzzer an GPIO19, passiv (die LilyGO-Beispiele erzeugen den Ton per PWM). Melodien spielt die Aktion `esphome.t_encoder_shield_play_rtttl` mit `song`, z. B. `beep:d=16,o=5,b=180:c6`.

## MQTT statt API
In der YAML den Block `api:` durch `mqtt: {broker: ..., username: ..., password: ...}` ersetzen. ESPHome meldet die Entitäten dann per MQTT-Discovery an Home Assistant.

## Stand der Prüfung
- Die CH552-Firmware lässt sich kompilieren (6987 Byte von 14336). Ihre Parser- und Tastenlogik habe ich mit Mock-Funktionen auf dem PC getestet.
- Die ESPHome-YAML besteht `esphome config` und `esphome compile` (ESPHome 2026.11.2; RAM 26,1 %, Flash 50,4 %). Einzige Warnung: GPIO15 ist ein Strapping-Pin. Er ist von LilyGO als UART-RX vorgegeben.
- **An echter Hardware getestet (8. Dezember 2026):** Beide Chips sind geflasht.
  - Die UART-Verbindung (`K..`-Zeilen und `A r g b`) funktioniert.
  - Shield-Tasten 1/2, Encoder-Taster und Encoder-Drehung kommen in Home Assistant an. Im Uhrzeigersinn zählt der Encoder positiv, 1 Schritt pro Raste.
  - Shield-LEDs, WS2812-LEDs (Farbreihenfolge GRB stimmt) und Buzzer funktionieren.

## Hinweise aus dem Test
- Den CH552 unter Linux flashen: `ch55xtool -f ch552_firmware.bin -r` (`pip install ch55xtool`). Die `.bin` entsteht aus der `.hex`, z. B. mit `objcopy -I ihex -O binary`. Für den USB-Zugriff braucht es root oder eine udev-Regel für `4348:55e0`. Der I/O-Fehler ganz am Ende (nach „Flashing chip. Done.“) ist harmlos.
- Nach dem Flashen meldet sich der CH552 per USB als `1209:c550 CH55xduino`. Das kommt vom Arduino-Core, die Firmware selbst nutzt USB nicht.
- Der T-U2T erscheint als `1a86:55d4` (CH9102) bzw. `/dev/ttyACM*`. Er versorgt den T-Encoder auch mit Strom.
- ESPHome 2026.11 loggt Zustandsänderungen nicht auf DEBUG-Ebene. Zum Prüfen die Entitäten in Home Assistant ansehen.

## Stromversorgung
Der Strom fließt nur vom T-Encoder zum Shield, nicht umgekehrt. Laut Schaltplan (`T-Encoder shield-V1.0.pdf`) hängt Pin 1 der Stiftleiste (VUSB, 5 V vom T-Encoder) über die Schottky-Diode D4 (SS34) am 5-V-Netz des Shields. Die Diode lässt Strom nur zum Shield durch. Der Micro-USB des Shields versorgt deshalb nur das Shield selbst (CH552, APA102), aber **nie den ESP32**.

- So geht es: Den T-Encoder mit 5 V versorgen, dann läuft das Shield über D4 mit. Der Micro-USB am Shield bleibt leer.
- Die USB-C-Buchse des T-Encoders ist kein normales USB. CC ist mit GPIO0 verbunden, D+/D− mit UART0 und SBU mit EN (siehe T-Encoder-Schaltplan). Ein USB-C-auf-C-Netzteil liefert dort keinen Strom, weil der Pulldown-Widerstand an CC fehlt.
- Am einfachsten steckt der T-U2T dauerhaft an einem USB-Netzteil. Alternativ gehen 5 V direkt an die Stiftleisten des T-Encoders: P3 Pin 1 (VBUS) und P4 Pin 4 (GND).
- D4 nicht überbrücken: Hängen dann beide USB-Seiten an Strom, speisen sie sich gegenseitig zurück.

