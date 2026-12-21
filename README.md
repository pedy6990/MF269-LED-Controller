# MF269 LED Controller

Userspace AW9106B LED controller for the ZTE MF269 running OpenWrt.

The project exposes four AW9106B hardware LED channels as standard Linux LED class devices through the kernel uleds interface. They can be managed through OpenWrt standard LED configuration in LuCI.

## Hardware

- Device: ZTE MF269
- LED controller: AW9106B
- I2C bus: 0
- I2C address: 0x5b
- Expected chip ID: 0x23
- GPIO54: AW9106B reset/enable line, held high by the GPIO54 Keeper service.

## LED channels

| Linux LED name | AW9106B PWM register |
|---|---:|
| mf269:blue:wifi | 0x20 |
| mf269:orange:wifi | 0x21 |
| mf269:blue:network | 0x23 |
| mf269:orange:network | 0x24 |

## Package

The project is distributed as one APK:

`mf269-led-controller-1.0.0-r3.apk`

The package includes:

- Four standard Linux LED class devices through uleds.
- Lua workers supervised by procd.
- AW9106B initialization retry service.
- GPIO54 Keeper service.
- UCI configuration for controller and brightness settings.
- Command-line management through `mf269-leds`.
- LED trigger configuration helper.

The package depends on `gpiod-tools` for the GPIO54 Keeper service.

Both services are enabled during installation:
- `mf269-gpio54`: holds GPIO54 high.
- `mf269-uleds`: manages the four LED channels.

## Hardware protection

- GPIO54 is controlled only by its separate Keeper service, not by the LED workers.
- The stock white power LED on GPIO56 is not modified.
- Original LuCI files are not patched.
- The standard LuCI LED configuration interface is used.
- The trigger helper applies defaults without continuously overriding later user changes.

## Requirements

- ZTE MF269 with compatible OpenWrt firmware.
- OpenWrt 25.12.0, qualcommax/ipq807x.
- AW9106B connected to I2C bus 0.
- `kmod-leds-uleds`
- `kmod-i2c-core`
- `i2c-tools`
- `gpiod-tools`
- Lua, `luci-lib-nixio`, and UCI.

## Build

GitHub Actions builds one APK using the OpenWrt 25.12.0 qualcommax/ipq807x SDK.

## License

GPL-2.0-only. See [LICENSE](LICENSE).
