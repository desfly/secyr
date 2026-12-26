# Boiler remote telemetry (future numeric voltage measurement)

Current Stage 1 (owner decision 2026-12-26): two Liludin 1-bit AC 220 V optocoupler detection modules, one per heater, and DS18B20 via ESP32-C3 BLE. See the [hardware passport](BOILER_HARDWARE_PASSPORT.md) for exact model, photo and verification requirements. All numeric-meter proposals below are deferred to a later stage; no current or power values are available from these detectors.

## Architecture (future numeric metering stage)
An independent ESP32-C3 BLE peripheral measures temperature with DS18B20
in an approved dry thermowell and receives numeric AC True RMS voltage
from a certified, separately powered, galvanically isolated transducer.
The voltage measurement point is the heating element terminals, after
the heater's thermostat. Existing HomeGuard outputs and safety thermostat
remain untouched. No live hardware changes are approved by this document.
 
Preferred multifunction candidate: Qeed QI-POWER-485-50 (non-LV), external
12/24 V DC supply, RS485 Modbus RTU, reinforced voltage-input isolation,
CAT III up to 600 V, integrated current sensor. Rated current measurement
range 5–50 A; validate actual accuracy near 8.7 A and zero/low-current
behavior before selecting. Reference: https://admin.qeed.it/admin/uploads/qi-power-485-xxx-rev.b.1-eng.pdf and https://admin.qeed.it/admin/uploads/manqipower485eng.pdf .
Alternative: Iskra MT440 multifunction transducer, single phase, independent
auxiliary supply and RS485 option. MT416 below is voltage-only fallback.
Candidate voltage-only hardware: Iskra MT416, 50/60 Hz, universal auxiliary
24 V DC supply, RS485 Modbus RTU option, 0–600 V AC auto-range.
See https://www.iskra.eu/f/docs/Merilni-pretvorniki-in-nadzorni-rele/P_MT416_EN_22946501_DATA_SHEET_Ver_3.01.pdf
and https://www.iskra.eu/f/docs/Measuring_transducers/K_MT416_418_GB_22946501_Users_Manual_Ver_1.06.pdf .
Confirm exact variant, isolation and installation class, availability,
register map and actual zero-range accuracy before purchasing or installing.
24 V auxiliary supply and C3 power must remain available when the
heating output is switched off. Do not use a non-isolated USB service
port on an energized meter. Electrical installation by qualified personnel.

## Interface contract (proposed version 1)
- BLE GATT authenticated bonded connection; encrypted, known identity;
  no actuator capability on the sensor. Notifications and authenticated
  initial read. Reconnect automatically; reject replay/duplicate/stale.
- Sample identity: boot_nonce, sequence, monotonic sample age.
- temperature_centi_c: signed centi-degrees C, plus temperature_valid
  and independent sample age. Check OneWire CRC and presence.
- heater_voltage_mv_rms: unsigned millivolts RMS, plus voltage_valid
  and independent sample age. Read the manufacturer's documented
  voltage register; verify Modbus CRC, exception and plausible range.
- heater_current_ma_rms: unsigned RMS milliamps; heater_active_power_mw:
  signed active milliwatts (meter's true active power register, not U*I);
  heater_energy_wh: cumulative import energy if available; each with validity
  and sample age. Optional frequency and power factor. No invented zero when
  stale; store meter counter epoch/reset, never produce negative consumption
  on reset/rollover. Low-current accuracy and detection threshold require bench
  validation; do not assume the meter is a leakage or safety detector.
- Diagnostics: communication_error, sensor_error, supply state if measured.
- Proposed period 2 s; data older than 10 s invalid (bench-test and tune).
  Invalid samples must never be reinterpreted as 0 V or 0 degrees.
- Bicept stores numeric values, validity, received time, node identity
  and separate commanded output state. Mark stale readings as unknown.
- HomeGuard is the local supervisor; Raspberry Pi not required.
  Before activation, qualify startup/reconnect, stale timeout and interlocks.

Important: voltage at the heater is not contactor auxiliary-contact
feedback. The thermostat can open normally while the output is enabled;
voltage may be present even if the heater element is open-circuit.
Only a separately validated feedback input can establish contactor state;
the added current and active power measurement provide evidence of actual
energy consumption, not proof of safe isolation or heat transfer.
Unexpected heater voltage while permission is OFF raises a latched
alarm after qualified time. Voltage present/absent thresholds and
hysteresis require commissioning. A displayed 0 V is not proof of
electrical isolation. No software override of factory thermostat or
thermal cutout. Do not command actual outputs until commissioned.

## Acceptance tests
Valid numeric voltage and zero with meter powered, Modbus timeout/CRC,
BLE drop and restart, replay/stale, missing temperature, thermostat
opening normally, voltage present when command OFF, voltage present with absent current/power,
normal approximately 2 kW load, energy counter reset, independent power
outage, and log continuity. Test with a safe bench fixture first.
This is an architecture addition only; driver, BLE service, integration,
hardware checkout and acceptance are not implemented by this document.
