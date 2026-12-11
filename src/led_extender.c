// SPDX-License-Identifier: GPL-2.0-or-later

/*
 * BMP Boost LED Extender の LED を、起動時に本体のステータス LED と同じパターンで点滅させる
 * (動作確認用)。真似るのは zmk-feature-status-led の起動時の電池残量表示だけで、
 * 起動 500ms 後に残量に応じて 1〜3 回点滅する。アドバタイズ中・接続時の点滅は真似しない。
 *
 * ステータス LED はシステムワークキューの中で k_sleep しながら点滅させるので、
 * 同じキューに積むと向こうの点滅が終わるまで待たされる。k_timer で独立に回し、同時に点滅させる。
 */

#include <zephyr/devicetree.h>

#define LED_EXTENDER_NODE DT_NODELABEL(led_extender)

#if DT_NODE_HAS_STATUS(LED_EXTENDER_NODE, okay)

#include <zephyr/drivers/gpio.h>
#include <zephyr/init.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zmk/battery.h>

LOG_MODULE_REGISTER(led_extender, CONFIG_ZMK_LOG_LEVEL);

#if !IS_ENABLED(CONFIG_ZMK_STATUS_LED)
#error "led-extender はステータス LED と同じ間隔で点滅させるため CONFIG_ZMK_STATUS_LED=y が必要"
#endif

/* status_led.c と同じ: 初期化から 500ms 待ってから点滅を始める */
#define START_DELAY_MS 500
#define BLINK_ON_MS CONFIG_ZMK_STATUS_LED_BATTERY_BLINK_MS
#define BLINK_OFF_MS CONFIG_ZMK_STATUS_LED_BATTERY_PAUSE_MS

/* status_led.c の show_battery_level() と同じしきい値 (%) */
#define BATTERY_HIGH_PERCENT 70
#define BATTERY_MID_PERCENT 30

#define LED_SPEC(node_id) GPIO_DT_SPEC_GET(node_id, gpios)

static const struct gpio_dt_spec leds[] = {
    DT_FOREACH_CHILD_STATUS_OKAY_SEP(LED_EXTENDER_NODE, LED_SPEC, (, ))};

static struct k_timer blink_timer;

/* 点灯と消灯の切り替えの残り回数。負なら未開始 */
static int remaining_toggles = -1;

static int blink_count_for_battery(void) {
    const uint8_t level = zmk_battery_state_of_charge();

    if (level > BATTERY_HIGH_PERCENT) {
        return 3;
    }
    if (level > BATTERY_MID_PERCENT) {
        return 2;
    }
    return 1;
}

static void set_all_leds(bool on) {
    for (size_t i = 0; i < ARRAY_SIZE(leds); i++) {
        gpio_pin_set_dt(&leds[i], on ? 1 : 0);
    }
}

/* タイマー割り込みから呼ばれる。GPIO の出力変更と電池残量の読み出し (保持値) は割り込みから呼べる */
static void blink_step(struct k_timer *timer) {
    if (remaining_toggles < 0) {
        remaining_toggles = 2 * blink_count_for_battery();
    }

    const bool turn_on = (remaining_toggles % 2) == 0;
    set_all_leds(turn_on);
    remaining_toggles--;

    if (remaining_toggles > 0) {
        k_timer_start(timer, K_MSEC(turn_on ? BLINK_ON_MS : BLINK_OFF_MS), K_NO_WAIT);
    }
}

static int led_extender_init(void) {
    for (size_t i = 0; i < ARRAY_SIZE(leds); i++) {
        if (!gpio_is_ready_dt(&leds[i])) {
            LOG_ERR("LED %zu: GPIO device not ready", i);
            return -ENODEV;
        }

        const int ret = gpio_pin_configure_dt(&leds[i], GPIO_OUTPUT_INACTIVE);
        if (ret < 0) {
            LOG_ERR("LED %zu: failed to configure GPIO (%d)", i, ret);
            return ret;
        }
    }

    k_timer_init(&blink_timer, blink_step, NULL);
    k_timer_start(&blink_timer, K_MSEC(START_DELAY_MS), K_NO_WAIT);
    return 0;
}

SYS_INIT(led_extender_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);

#endif /* DT_NODE_HAS_STATUS(LED_EXTENDER_NODE, okay) */
