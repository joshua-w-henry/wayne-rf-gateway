# Wayne RF Gateway v0.1.0 — Bench Edition

Classic ESP32 DevKit (30-pin), Freenove universal breakout, 433 MHz CC1101.
USB only; no Wi-Fi, MQTT, persistent state or automated transmission. Source prototype, not hardware validated.

## Wiring

| CC1101 pin | Signal | ESP32 | Freenove yellow |
|---|---|---|---|
|1|GND|GND|L2|
|2|VCC|3V3|L1|
|3|GDO0|GPIO4|L5|
|4|CSN|GPIO5|L8|
|5|SCK|GPIO18|L9|
|6|MOSI|GPIO23|L15|
|7|MISO|GPIO19|L10|
|8|GDO2|GPIO16|L6|

Verify module markings and 3.3 V rail, attach antenna; disconnect USB before changing wiring. GDO2 is unused by this firmware; can remain connected as input. Do not connect 5 V. No external breakout barrel power needed.

## Build and upload

Open the project directory in VS Code with PlatformIO installed. From PlatformIO terminal:

```
pio run
pio run -t upload
pio device monitor -b 115200
```

Use a serial terminal that sends newline/CR on Enter. If needed choose the correct COM port via `pio device list` and `--upload-port COMx` / `--port COMx`.

## First test

1. Confirm `CC1101 SPI OK` and `RX READY`. If SPI fails, turn power off and check wiring.
2. Press light, low, medium, high and fan toggle on your own remote individually. Record the observed packets and check address consistency. `raw on` prints timing entries from decoded 24-bit packets only (not a full edge sniffer).
3. Check the community map against observations. Type `learn` immediately after pressing a known button on your remote; it selects the latest matching candidate address and timing in RAM. `status` shows it. Reset or `forget` clears the TX authorization.
4. With the fan in view, use `send light` once to test transmission, then `send low`, `send medium`, `send high` as appropriate. Send only to your own appliance and use the lowest useful transmit power. No automatic retry or transmission on boot. A TX log confirms the local send routine completed, not physical appliance state.
5. Return logs and observed results. Toggle semantics, repeat count, RX bandwidth and pulse timings remain bench hypotheses.

Commands: `help`, `status`, `commands`, `raw on`, `raw off`, `learn`, `forget`, `send <name>`.

Sources:
- https://community.home-assistant.io/t/artika-led-fandalier/923816 (community command values and 24-bit protocol)
- https://github.com/LSatan/SmartRC-CC1101-Driver-Lib/tree/v2.5.7 (pinned radio driver)
- https://github.com/sui77/rc-switch (pulse codec)
- https://www.cdebyte.com/products/E07-M1101D-SMA/2 (reference module pinout)
