/*
 * Lights one WS2812 LED to show the active Bluetooth profile:
 * profile N lights strip pixel (FIRST_PIXEL + N), all other pixels are off.
 * Requires the built-in RGB underglow to be disabled (it owns the strip).
 */

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/led_strip.h>
#include <zephyr/init.h>
#include <zephyr/logging/log.h>

#include <zmk/ble.h>
#include <zmk/event_manager.h>
#include <zmk/events/ble_active_profile_changed.h>
#include <zmk/events/activity_state_changed.h>
#include <zmk/activity.h>
#include <zmk/ext_power.h>

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#define STRIP_NODE DT_CHOSEN(zmk_underglow)
#define STRIP_LEN DT_PROP(STRIP_NODE, chain_length)

static const struct device *strip = DEVICE_DT_GET(STRIP_NODE);
static struct led_rgb pixels[STRIP_LEN];

static void show(bool on) {
    const struct device *ext = DEVICE_DT_GET_ANY(zmk_ext_power_generic);

    memset(pixels, 0, sizeof(pixels));
    if (on) {
        int idx = CONFIG_ZMK_BT_PROFILE_LED_FIRST_PIXEL + zmk_ble_active_profile_index();
        if (idx >= 0 && idx < STRIP_LEN) {
            pixels[idx] = (struct led_rgb){.r = CONFIG_ZMK_BT_PROFILE_LED_RED,
                                           .g = CONFIG_ZMK_BT_PROFILE_LED_GREEN,
                                           .b = CONFIG_ZMK_BT_PROFILE_LED_BLUE};
        }
        if (ext) {
            ext_power_enable(ext);
        }
    }

    int rc = led_strip_update_rgb(strip, pixels, STRIP_LEN);
    if (rc) {
        LOG_ERR("bt profile led update failed: %d", rc);
    }

    if (!on && ext) {
        ext_power_disable(ext);
    }
}

static int listener(const zmk_event_t *eh) {
    const struct zmk_activity_state_changed *act = as_zmk_activity_state_changed(eh);
    if (act) {
        show(act->state == ZMK_ACTIVITY_ACTIVE);
        return 0;
    }
    show(zmk_activity_get_state() == ZMK_ACTIVITY_ACTIVE);
    return 0;
}

ZMK_LISTENER(bt_profile_led, listener);
ZMK_SUBSCRIPTION(bt_profile_led, zmk_ble_active_profile_changed);
ZMK_SUBSCRIPTION(bt_profile_led, zmk_activity_state_changed);

static int init(void) {
    if (!device_is_ready(strip)) {
        LOG_ERR("LED strip not ready");
        return -ENODEV;
    }
    show(true);
    return 0;
}

SYS_INIT(init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);
