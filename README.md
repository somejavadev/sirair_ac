# sirair_ac

ESPHome external `climate_ir` component for Sirair (Unity Intelligent) DC
Inverter split air conditioners - tested on model **CHS-18IN/S**.

The protocol was reverse-engineered from raw IR captures of the original
remote (no official documentation exists for this protocol), so please read
the [Known limitations](#known-limitations) section before relying on it.

## Features

- Power on/off
- Mode: Cool, Heat, Dry, Auto, Fan Only
- Temperature: 16–31°C, 1° steps
- Fan speed: Auto, Low, Medium, High
- Swing: Off, Vertical, Horizontal, Both

## Installation

Add this repository as an external component and declare the platform in
your `climate:` section.

```yaml
external_components:
  - source: github://somejavadev/sirair_ac
    components: [sirair_ac]

remote_transmitter:
  pin: GPIOXX          # the GPIO your IR LED is connected to
  carrier_duty_percent: 50%

climate:
  - platform: sirair_ac
    name: "AC"
```

Replace `GPIOXX` with the GPIO on your board that your IR transmitter is
wired to. If you also want ESPHome to read commands from the original
remote (e.g. to keep state in sync), add a `remote_receiver:` block and
point it out with `receiver_id:`:

```yaml
remote_receiver:
  - id: ir_receiver
    pin: GPIOYY
    dump: all

climate:
  - platform: sirair_ac
    name: "AC"
    receiver_id: ir_receiver
```

### Pinning a specific version

To avoid picking up unreviewed changes, pin to a tag or commit instead of
tracking the default branch:

```yaml
external_components:
  - source: github://somejavadev/sirair_ac@v1.0.0
    components: [sirair_ac]
```

### Using a local copy

If you'd rather vendor the component instead of pulling it from GitHub on
every build, clone/download this repo and copy the `components/sirair_ac`
folder next to your ESPHome YAML file, then point at it locally:

```yaml
external_components:
  - source:
      type: local
      path: components
    components: [sirair_ac]
```

## Compatibility

Confirmed working on:

- **CHS-18IN/S** (Sirair / Unity Intelligent, DC Inverter split)

Other Sirair models, or units sold under different badges but built by the
same OEM, may well use the identical protocol - if you try this on a
different model, please open an issue (or a PR updating this list) with the
result.

## Known limitations

This protocol was decoded empirically by comparing raw IR captures across
different remote button presses, not from a datasheet, so a few things are
unverified or unimplemented:

- **Several byte positions in the 15-byte frame were always `0x00`** in
  every capture taken. They may be genuinely unused, or they may control
  features (turbo, sleep, timer, display, etc.) that weren't exercised
  during capture. If a button on your physical remote doesn't have an
  equivalent here, this is likely why.
- **One flag byte (set only in Heat/Auto mode) is reproduced but its
  purpose isn't confirmed** - it was simply always present in captures of
  those two modes, so the component sets it the same way, but we don't know
  what it actually controls.
- **Swing "Both" (horizontal + vertical simultaneously) was never captured
  from a real remote** - it's inferred from the two swing bits being
  independent flags elsewhere. It should work, but hasn't been confirmed
  against real hardware.

If you turn on `logger:`, `transmit_state()` logs the exact 15 bytes it's
about to send under the `sirair_ac.climate` tag - useful for comparing
against a fresh capture if you're debugging a specific feature.

## Protocol reference

38kHz carrier, 15-byte frame, bits sent LSB-first within each byte.

| Byte | Meaning |
|---|---|
| 0 | constant `0x56` |
| 1 | temperature = target °C + 92 |
| 2, 3 | unused / unconfirmed (`0x00`) |
| 4 | bits4-6 mode (1=Heat, 2=Cool, 3=Dry, 4=Auto, 5=Fan); bits0-1 fan speed (0=Auto, 1=High, 2=Low, 3=Medium) |
| 5 | bit0 = H-swing, bit1 = V-swing, bits6-7 = `11` for power OFF |
| 6 | `0x40` when mode is Heat or Auto, else `0x00` (purpose unconfirmed) |
| 7-13 | unused / unconfirmed (`0x00`) |
| 14 | checksum = sum of the high+low nibbles of bytes 0-13 |

Timing: header mark 8500µs / space 4200µs, bit mark 600µs, "0" bit space
550µs, "1" bit space 1600µs, footer mark 600µs / space 10000µs.

## Contributing

If you have a compatible unit and can capture IR data for features not yet
covered here (turbo, sleep, timer, display toggle, etc.), pull requests are
welcome. The easiest way to capture data is a `remote_receiver:` with
`dump: all` and comparing the raw Pronto output before/after pressing a
single button on the original remote, one change at a time.

## License

MIT