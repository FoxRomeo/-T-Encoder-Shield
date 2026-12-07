# T-Encoder-Shield

Firmware für den Mikrocontroller eines Encoder-Shields (CH55x-Controller, Arduino-Core *ch55xduino*) mit **7 RGB-LEDs** und **zwei Tastern**. Das Shield wird über eine serielle Schnittstelle von einem Host (z. B. ESP32) gesteuert.

## Funktion

- **Serielle Schnittstelle:** `Serial0`, 19200 Baud
- **LEDs setzen:** Befehl `<index> <r> <g> <b>` (durch Zeilenende abgeschlossen), z. B. `3 255 0 0` setzt LED 3 auf Rot. Gültige Indizes: 0–6.
- **Taster:** Zustandswechsel werden entprellt (50 ms) und als Text gemeldet:
  `Button 1 pressed`, `Button 1 released`, `Button 2 pressed`, `Button 2 released`

## Pinbelegung

| Funktion | Pin |
|----------|-----|
| LED-Daten (SPI) | P1.5 |
| LED-Takt (SPI) | P1.7 |
| Taster 1 | P1.4 |
| Taster 2 | P3.2 |

## Build

Mit der Arduino IDE und dem Boardpaket [ch55xduino](https://github.com/DeqingSun/ch55xduino) den Sketch `T-Encoder-Shield.ino` öffnen und hochladen.
