# LILYGO integration design — draft

Existing WS69 v4.1 source inspected on ThinkPad in `wayne-ws69-lilygo`. Existing production firmware remains unchanged. Do not publish its secrets.h or local credentials.

## Existing resources (verified from source)

- SX1276 RadioLib 7.7.1, SPIClass(VSPI), SCK=5 MISO=19 MOSI=27 NSS=18; DIO0=26, RESET=23, DIO1=33; GPIO25 packet LED.
- 915.0105 MHz FSK; WS69 ID 34; payload ready polled in main loop as well as interrupt. Existing radio settings and packet handling must remain intact.
- Network service: PubSubClient 2.8 on separate FreeRTOS task; weather samples passed by queue; test/primary role persisted; retained role command respected. Preserve all current weather topics, role behavior and HA entities.
- Existing OLED on I2C; verify actual GPIO assignments and SD-card wiring before selecting CC1101 CS/GDO pins.

## Proposed integration

Prefer using RadioLib CC1101 with the existing SPIClass instance to avoid legacy driver global SPI reconfiguration. Confirm asynchronous OOK direct-mode settings and validate on bench before adopting. Separate CS, independent data GPIO; GDO2 optional. Deassert both CS lines when idle; no SPI calls in interrupts. All radio SPI access serialized by one owner or explicit mutex. Do not run blocking RCSwitch send inside weather polling loop: implement nonblocking hardware-timed TX (RMT) or equivalent, with short serialized radio setup/teardown. RX callbacks only record timing/event data, with bounded buffers. Test coexistence under repeated 433 MHz TX, including potential receiver desensitization.

## MQTT

Separate logical gateway identity and proposed `wayne/rf` namespace; preserve `weather/ws69/34` exactly. One network task may own both logical services and route commands by topic, using queues to radio owner. Distinct retained discovery and availability topics; shared physical connection implies both go unavailable on disconnect. No retained actuator commands, no TX on boot/reconnect. Explicitly handle duplicate command delivery; toggle-only commands cannot guarantee absolute state. Distinguish observed/assumed state from verified feedback. Expose per-fan HA entities only after command semantics are proven.

## Regression gates

1. Finish bench RX/TX map and repeat behavior tests.
2. Preserve original weather project and known-good binary; create separate integration working copy/branch with secrets excluded.
3. Establish baseline packet rate, freshness, CRC/error counts and MQTT reconnect behavior.
4. Verify exact board pin availability and current budget; bench integrated radio driver with no production deployment.
5. Validate simultaneous RX, 433 TX, weather OLED and MQTT under load. Compare against baseline.
6. Controlled deployment with rollback and no change to production weather topic or HA IDs.
