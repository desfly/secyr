# Independent boiler controller — staged, dry-run

HW678 has W5500 Ethernet, existing BLE, I2C DS3231 address 0x68 and NVS.
Existing outputs are not boiler-specific; GPIO and MCP23017 assignments,
existing valve, siren, light and relay semantics are unchanged. No output
binding, relay command or hardware changes are made in this branch.

The portable controller accepts fresh independently validated inputs,
schedule 23:00 inclusive to 07:00 exclusive Kyiv local time, bounded remote
manual lease 30/60/120 minutes, and persistent Off/Auto mode. Manual leases
are not restored on reboot. Physical selector Off overrides demand; physical
Manual and remote manual still require confirmed grid, budget, thermal and
feedback safeguards. Unknown inputs inhibit demand. Feedback disagreement
after 3 seconds latches an inhibit until reboot; unexpected energized feedback
on startup latches immediately. Ring journal is RAM-only with loss counter.
Authenticated commands use a common sequence and per-boot nonce and short
monotonic deadline. ACK acceptance is not confirmation of contactor state.

The new read-only DS3231 method rejects oscillator-stop and invalid BCD/calendar
without changing existing clock read/write behavior. The NVS adapter uses
private namespace hg_boiler; missing or unrecognized mode returns Off.
A trusted UTC RTC commissioning step and Kyiv timezone conversion must be
established before scheduling; no existing clock is assumed to be UTC.

Not wired into app_main or the live HTTP/BLE command router: no hardware I/O,
runtime input sampling, persistent event journal, or relay actuation.
Hardware and authenticated transport integration, feedback commissioning
and fault recovery require separate approval/testing before energizing.
