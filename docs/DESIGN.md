# MF269 LED Controller Design

## Target
- Device: ZTE MF269
- OpenWrt: 25.12.0
- Kernel: 6.12.71
- Target: qualcommax/ipq807x
- Architecture: aarch64_cortex-a53

## Hardware
- Controller: AW9106B
- I2C bus: 0
- I2C address: 0x5b
- Chip ID register: 0x10
- Expected chip ID: 0x23
- Reset GPIO: 54, active high
- Reset GPIO keeper is externally managed and must not be terminated.

## PWM Mapping
| LED | Register |
|---|---|
| WiFi Blue | 0x20 |
| WiFi Orange | 0x21 |
| Network Blue | 0x23 |
| Network Orange | 0x24 |

## Linux LED Names
- mf269:blue:wifi
- mf269:orange:wifi
- mf269:blue:network
- mf269:orange:network

## Architecture
- Linux uleds provides four LED class devices.
- A userspace daemon owns the uleds and I2C file descriptors.
- The daemon is supervised by procd.
- UCI stores persistent brightness settings.
- The CLI uses the standard LED sysfs interface for brightness changes.
- Original LuCI files remain untouched.

## Safety
- Never terminate the GPIO54 keeper.
- Validate the AW9106B chip ID before writing registers.
- Do not use PWM register readback as the sole indicator of output state.
