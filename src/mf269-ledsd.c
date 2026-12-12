#define _GNU_SOURCE

#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <linux/uleds.h>
#include <linux/i2c.h>
#include <linux/i2c-dev.h>
#include <sys/ioctl.h>
#include <stdint.h>
#include <limits.h>
#include <uci.h>

#define LED_COUNT 4
#define MAX_BRIGHTNESS 255

#define UCI_CONFIG_PACKAGE "mf269-leds"

struct daemon_config {
    unsigned int bus;
    uint8_t address;
    int enabled;
    int brightness[LED_COUNT];
};



static struct uci_section *find_section(
    struct uci_context *ctx,
    struct uci_package *pkg,
    const char *type,
    const char *name)
{
    struct uci_element *element;

    uci_foreach_element(&pkg->sections, element) {
        struct uci_section *section = uci_to_section(element);

        if (strcmp(section->type, type) == 0 &&
            strcmp(section->e.name, name) == 0)
            return section;
    }

    (void)ctx;
    return NULL;
}

static int parse_unsigned(const char *value, int base,
                          unsigned long maximum,
                          unsigned long *result)
{
    char *end = NULL;
    unsigned long parsed;

    if (value == NULL || *value == '\0' || *value == '-')
        return -1;

    errno = 0;
    parsed = strtoul(value, &end, base);

    if (errno != 0 || end == value || *end != '\0' ||
        parsed > maximum)
        return -1;

    *result = parsed;
    return 0;
}

static int load_config(struct daemon_config *config)
{
    static const char *channel_names[LED_COUNT] = {
        "wifi_blue",
        "wifi_orange",
        "network_blue",
        "network_orange"
    };

    struct uci_context *ctx;
    struct uci_package *pkg = NULL;
    struct uci_section *section;
    const char *value;
    unsigned long parsed;
    int i;
    int result = -1;

    ctx = uci_alloc_context();
    if (ctx == NULL) {
        fprintf(stderr, "Unable to allocate UCI context\n");
        return -1;
    }

    if (uci_load(ctx, UCI_CONFIG_PACKAGE, &pkg) != UCI_OK) {
        fprintf(stderr, "Unable to load UCI package: %s\n",
                UCI_CONFIG_PACKAGE);
        goto out;
    }

    section = find_section(ctx, pkg, "controller", "main");
    if (section == NULL) {
        fprintf(stderr, "Missing controller.main section\n");
        goto out;
    }

    value = uci_lookup_option_string(ctx, section, "bus");
    if (parse_unsigned(value, 10, UINT_MAX, &parsed) < 0) {
        fprintf(stderr, "Invalid I2C bus configuration\n");
        goto out;
    }
    config->bus = (unsigned int)parsed;

    value = uci_lookup_option_string(ctx, section, "address");
    if (parse_unsigned(value, 0, 0x7f, &parsed) < 0) {
        fprintf(stderr, "Invalid I2C address configuration\n");
        goto out;
    }
    config->address = (uint8_t)parsed;

    value = uci_lookup_option_string(ctx, section, "enabled");
    if (value == NULL ||
        (strcmp(value, "0") != 0 && strcmp(value, "1") != 0)) {
        fprintf(stderr, "Invalid controller enabled option\n");
        goto out;
    }
    config->enabled = (value[0] == '1');

    for (i = 0; i < LED_COUNT; i++) {
        section = find_section(ctx, pkg, "channel", channel_names[i]);
        if (section == NULL) {
            fprintf(stderr, "Missing channel section: %s\n",
                    channel_names[i]);
            goto out;
        }

        value = uci_lookup_option_string(ctx, section, "brightness");
        if (parse_unsigned(value, 10, MAX_BRIGHTNESS, &parsed) < 0) {
            fprintf(stderr, "Invalid brightness for channel: %s\n",
                    channel_names[i]);
            goto out;
        }

        config->brightness[i] = (int)parsed;
    }

    result = 0;

out:
    if (pkg != NULL)
        uci_unload(ctx, pkg);

    uci_free_context(ctx);
    return result;
}

static const char *led_names[LED_COUNT] = {
    "mf269:blue:wifi",
    "mf269:orange:wifi",
    "mf269:blue:network",
    "mf269:orange:network"
};

static volatile sig_atomic_t running = 1;

static const uint8_t pwm_registers[LED_COUNT] = {
    0x20, 0x21, 0x23, 0x24
};


static int set_led_class_brightness(const char *name, int brightness)
{
    char path[128];
    char value[16];
    int fd;
    int length;
    size_t offset = 0;

    length = snprintf(path, sizeof(path),
                      "/sys/class/leds/%s/brightness", name);
    if (length < 0 || (size_t)length >= sizeof(path)) {
        errno = ENAMETOOLONG;
        return -1;
    }

    length = snprintf(value, sizeof(value), "%d\n", brightness);
    if (length < 0 || (size_t)length >= sizeof(value)) {
        errno = EINVAL;
        return -1;
    }

    fd = open(path, O_WRONLY | O_CLOEXEC);
    if (fd < 0)
        return -1;

    while (offset < (size_t)length) {
        ssize_t written = write(fd, value + offset,
                                (size_t)length - offset);

        if (written < 0 && errno == EINTR)
            continue;

        if (written <= 0) {
            if (written == 0)
                errno = EIO;
            close(fd);
            return -1;
        }

        offset += (size_t)written;
    }

    close(fd);
    return 0;
}

#define AW9106B_ID_REG 0x10
#define AW9106B_EXPECTED_ID 0x23

static int open_i2c_bus(unsigned int bus)
{
    char path[32];

    snprintf(path, sizeof(path), "/dev/i2c-%u", bus);
    return open(path, O_RDWR | O_CLOEXEC);
}

static int i2c_read_reg(int fd, uint8_t address,
                        uint8_t reg, uint8_t *value)
{
    struct i2c_msg messages[2];
    struct i2c_rdwr_ioctl_data transaction;
    uint8_t register_address = reg;

    if (fd < 0 || value == NULL || address > 0x7f) {
        errno = EINVAL;
        return -1;
    }

    memset(messages, 0, sizeof(messages));

    messages[0].addr = address;
    messages[0].len = 1;
    messages[0].buf = &register_address;

    messages[1].addr = address;
    messages[1].flags = I2C_M_RD;
    messages[1].len = 1;
    messages[1].buf = value;

    transaction.msgs = messages;
    transaction.nmsgs = 2;

    if (ioctl(fd, I2C_RDWR, &transaction) != 2)
        return -1;

    return 0;
}

static int i2c_write_reg(int fd, uint8_t address,
                         uint8_t reg, uint8_t value)
{
    struct i2c_msg message;
    struct i2c_rdwr_ioctl_data transaction;
    uint8_t data[2] = { reg, value };

    if (fd < 0 || address > 0x7f) {
        errno = EINVAL;
        return -1;
    }

    memset(&message, 0, sizeof(message));

    message.addr = address;
    message.len = sizeof(data);
    message.buf = data;

    transaction.msgs = &message;
    transaction.nmsgs = 1;

    if (ioctl(fd, I2C_RDWR, &transaction) != 1)
        return -1;

    return 0;
}

static void handle_signal(int signal_number)
{
    (void)signal_number;
    running = 0;
}

static int register_led(const char *name)
{
    struct uleds_user_dev device;
    int fd;

    memset(&device, 0, sizeof(device));
    snprintf(device.name, sizeof(device.name), "%s", name);
    device.max_brightness = MAX_BRIGHTNESS;

    fd = open("/dev/uleds", O_RDWR | O_CLOEXEC);
    if (fd < 0) {
        perror("open /dev/uleds");
        return -1;
    }

    {
        const char *data = (const char *)&device;
        size_t remaining = sizeof(device);

        while (remaining > 0) {
            ssize_t written = write(fd, data, remaining);

            if (written < 0 && errno == EINTR)
                continue;

            if (written <= 0) {
                if (written < 0)
                    perror("register uleds device");
                else
                    fprintf(stderr, "short uleds registration write\n");

                close(fd);
                return -1;
            }

            data += written;
            remaining -= (size_t)written;
        }
    }

    return fd;
}

int main(void)
{
    struct daemon_config config;
    struct pollfd poll_fds[LED_COUNT];
    int fds[LED_COUNT];
    int i2c_fd = -1;
    uint8_t chip_id = 0;
    int i;
    int exit_status = 1;
    int config_loaded = 0;

    memset(&config, 0, sizeof(config));

    signal(SIGINT, handle_signal);
    signal(SIGTERM, handle_signal);

    for (i = 0; i < LED_COUNT; i++)
        fds[i] = -1;

    if (load_config(&config) < 0) {
        fprintf(stderr, "Unable to load controller configuration\n");
        goto cleanup;
    }
    config_loaded = 1;

    if (!config.enabled) {
        fprintf(stderr, "MF269 LED controller is disabled\n");
        exit_status = 0;
        goto cleanup;
    }

    i2c_fd = open_i2c_bus(config.bus);
    if (i2c_fd < 0) {
        perror("open I2C bus");
        goto cleanup;
    }

    if (i2c_read_reg(i2c_fd, config.address,
                     AW9106B_ID_REG, &chip_id) < 0) {
        perror("read AW9106B chip ID");
        goto cleanup;
    }

    if (chip_id != AW9106B_EXPECTED_ID) {
        fprintf(stderr, "Unexpected AW9106B ID: 0x%02x\n", chip_id);
        goto cleanup;
    }

    fprintf(stderr, "AW9106B detected: ID 0x%02x\n", chip_id);

    for (i = 0; i < LED_COUNT; i++) {
        fds[i] = register_led(led_names[i]);
        if (fds[i] < 0)
            goto cleanup;

        poll_fds[i].fd = fds[i];
        poll_fds[i].events = POLLIN;
        poll_fds[i].revents = 0;

        fprintf(stderr, "Registered LED: %s\n", led_names[i]);
    }

    /* Consume the initial zero event generated by each uleds device. */
    for (i = 0; i < LED_COUNT; i++) {
        int initial_brightness;
        ssize_t count;

        do {
            count = read(fds[i], &initial_brightness,
                         sizeof(initial_brightness));
        } while (count < 0 && errno == EINTR && running);

        if (count != sizeof(initial_brightness)) {
            fprintf(stderr, "Unable to consume initial uleds event: %s\n",
                    led_names[i]);
            goto cleanup;
        }
    }

    /*
     * Restore through LED class sysfs. The kernel updates the LED
     * brightness and queues a uleds event for the normal poll loop.
     */
    for (i = 0; i < LED_COUNT; i++) {
        if (set_led_class_brightness(
                led_names[i], config.brightness[i]) < 0) {
            perror("restore LED class brightness");
            goto cleanup;
        }

        fprintf(stderr, "%s restore requested: %d\n",
                led_names[i], config.brightness[i]);
    }

    exit_status = 0;

    while (running) {
        int result = poll(poll_fds, LED_COUNT, -1);

        if (result < 0) {
            if (errno == EINTR)
                continue;

            perror("poll");
            exit_status = 1;
            break;
        }

        for (i = 0; i < LED_COUNT; i++) {
            if (poll_fds[i].revents & POLLIN) {
                int brightness;
                ssize_t count;

                do {
                    count = read(fds[i], &brightness,
                                 sizeof(brightness));
                } while (count < 0 && errno == EINTR && running);

                if (count == sizeof(brightness)) {
                    if (brightness < 0 || brightness > MAX_BRIGHTNESS) {
                        fprintf(stderr, "Invalid brightness: %d\n",
                                brightness);
                    } else if (i2c_write_reg(
                                   i2c_fd, config.address,
                                   pwm_registers[i],
                                   (uint8_t)brightness) < 0) {
                        perror("write AW9106B PWM register");
                        exit_status = 1;
                        running = 0;
                        break;
                    } else {
                        fprintf(stderr, "%s brightness applied: %d\n",
                                led_names[i], brightness);
                    }
                } else if (count == 0) {
                    fprintf(stderr, "uleds device closed: %s\n",
                            led_names[i]);
                    exit_status = 1;
                    running = 0;
                    break;
                } else if (count < 0 && errno != EINTR) {
                    perror("read uleds");
                    exit_status = 1;
                    running = 0;
                    break;
                }
            }

            if (poll_fds[i].revents & (POLLERR | POLLHUP | POLLNVAL)) {
                fprintf(stderr, "uleds poll error: %s\n", led_names[i]);
                exit_status = 1;
                running = 0;
                break;
            }

            poll_fds[i].revents = 0;
        }
    }

cleanup:
    /*
     * CLI commits enabled=0 before stopping the service.
     * On deliberate disable, switch off only the four AW9106B outputs.
     */
    if (i2c_fd >= 0 && config_loaded && !running) {
        struct daemon_config current_config;

        if (load_config(&current_config) == 0 &&
            !current_config.enabled) {
            for (i = 0; i < LED_COUNT; i++) {
                if (i2c_write_reg(i2c_fd, config.address,
                                  pwm_registers[i], 0) < 0) {
                    perror("disable AW9106B PWM channel");
                    exit_status = 1;
                }
            }

            fprintf(stderr, "AW9106B PWM outputs disabled\n");
        }
    }

    for (i = 0; i < LED_COUNT; i++) {
        if (fds[i] >= 0)
            close(fds[i]);
    }

    if (i2c_fd >= 0)
        close(i2c_fd);

    fprintf(stderr, "MF269 LED daemon stopped\n");
    return exit_status;
}
