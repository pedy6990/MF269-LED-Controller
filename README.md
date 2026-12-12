# MF269 LED Controller

Userspace AW9106B LED controller for the ZTE MF269 running OpenWrt.

The project aims to expose four independently controllable hardware LEDs
as standard Linux LED class devices through the kernel uleds interface.
They can then be managed through OpenWrt's standard LED configuration
interface in LuCI.

## Hardware

- Device: ZTE MF269
- LED controller: AW9106B
- I2C bus: 0 (default configuration)
- I2C address: 0x5b (default configuration)
- Expected chip ID: 0x23

## LED channels

| Linux LED name | AW9106B PWM register |
|---|---:|
| mf269:blue:wifi | 0x20 |
| mf269:orange:wifi | 0x21 |
| mf269:blue:network | 0x23 |
| mf269:orange:network | 0x24 |

## Architecture

- Linux uleds provides the LED class devices.
- mf269-ledsd manages the uleds and I2C interfaces.
- UCI stores controller and brightness settings.
- procd supervises the daemon.
- mf269-leds provides command-line management.
- The original LuCI files are not modified.

## Requirements

- ZTE MF269 with a compatible OpenWrt build
- AW9106B accessible through I2C
- kmod-leds-uleds
- kmod-i2c-dev
- libuci

## Development status

This project is under active development. Package build, hardware
validation, LED class synchronization, and release testing are not
yet complete.

Do not consider the current source a production-ready release.

## License

GPL-2.0-only. See [LICENSE](LICENSE).
