# Linux ULED ABI

Reference: Linux kernel v6.12
Source:
- drivers/leds/uleds.c
- include/uapi/linux/uleds.h

## Registration structure

#define LED_MAX_NAME_SIZE 64

struct uleds_user_dev {
    char name[LED_MAX_NAME_SIZE];
    int max_brightness;
};

Expected structure size on target: 68 bytes.

## Registration
1. Open /dev/uleds once per LED.
2. Write exactly sizeof(struct uleds_user_dev).
3. Keep the file descriptor open for the LED lifetime.

## Brightness events
- Read an int (4 bytes).
- Reads block until brightness changes.
- Valid range: 0..max_brightness.
- Initial registration produces an initial zero event.

## Lifecycle
Closing a registered file descriptor unregisters that LED.

## Project settings
- max_brightness: 255
- Four independent file descriptors.
- Initial zero events must not overwrite persistent brightness.
