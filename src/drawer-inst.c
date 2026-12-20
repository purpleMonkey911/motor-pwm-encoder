/**
 * @file drawer-inst.c
 * 
 * @brief drawer instance for the app.
 * 
 * @copyright Copyright © 2026 Purple Monkey Software. All rights reserved.
 */

#include "app_config.h"
#include "drawer-inst.h"

static const DrawerConfig drawer_config = {
    .motor_config = {
        .pwm_config = {
            .control = {
                .port = DRAWER_PWM_GPIO_PORT,
                .pin  = DRAWER_PWM_GPIO_PIN,
            },
            .control_alt_func = DRAWER_PWM_GPIO_ALT_FUNC,
            .timer_index      = DRAWER_PWM_TIMER_INDEX,
            .timer_channel    = DRAWER_PWM_TIMER_CHANNEL,
            .input_freq_hz    = DRAWER_PWM_INPUT_FREQ_HZ,
            .output_freq_hz   = DRAWER_PWM_OUTPUT_FREQ_HZ,
        },
        .encoder_config = {
            .gpioA = {
                .port = DRAWER_ENC_GPIO_PORT,
                .pin  = DRAWER_ENC_GPIO_PIN_CHA,
            },
            .gpioA_alt_func = DRAWER_ENC_GPIO_ALT_FUNC,
            .gpioB = {
                .port = DRAWER_ENC_GPIO_PORT,
                .pin  = DRAWER_ENC_GPIO_PIN_CHB,
            },
            .gpioB_alt_func = DRAWER_ENC_GPIO_ALT_FUNC,
            .timer_index    = DRAWER_ENC_TIMER_INDEX,
            .chanA          = DRAWER_ENC_TIMER_CHAN_A,
            .chanB          = DRAWER_ENC_TIMER_CHAN_B,
        },
    },
    .power_pct = DRAWER_POWER_PCT,
    .button = {
        .port = DRAWER_BUTTON_GPIO_PORT,
        .pin = DRAWER_BUTTON_GPIO_PIN,
    },
#ifdef DRAWER_DEBUG
    .debug_config = {
        .gpio = {
            .tx = {
                .port = DRAWER_DEBUG_UART_GPIO_PORT,
                .pin = DRAWER_DEBUG_UART_GPIO_PIN_TX,
            },
            .tx_config = {
                .mode = GPIO_MODE_ALT_PP,
                .pull = GPIO_PULL_UP,
                .speed = GPIO_SPEED_HI,
                .alt_func = DRAWER_DEBUG_UART_GPIO_ALT_FUNC,
            },
            .rx = {
                .port = DRAWER_DEBUG_UART_GPIO_PORT,
                .pin = DRAWER_DEBUG_UART_GPIO_PIN_RX,
            },
            .rx_config = {
                .mode = GPIO_MODE_ALT_PP,
                .pull = GPIO_PULL_UP,
                .speed = GPIO_SPEED_HI,
                .alt_func = DRAWER_DEBUG_UART_GPIO_ALT_FUNC,
            },
        },
        .index = DRAWER_DEBUG_UART_INDEX,
        .baud = DRAWER_DEBUG_UART_BAUD,
        .data_bits = DRAWER_DEBUG_UART_DATA_BITS,
        .stop_bits = DRAWER_DEBUG_UART_STOP_BITS,
        .parity_bits = DRAWER_DEBUG_UART_PARITY_BITS,
        .xfer = DRAWER_DEBUG_UART_XFER,
        .flow_ctrl = DRAWER_DEBUG_UART_HW_FLOW_CTRL,
        .ring_buffer_size = DRAWER_DEBUG_UART_RING_BUFFER_SIZE_BYTES,
    },
#endif // DRAWER_DEBUG
};

static Drawer app_drawer = NULL;

DrawerStatus DrawerApp_Init(void) {
    Gpio button_ref = {
        .port = DRAWER_BUTTON_REF_PORT,
        .pin = DRAWER_BUTTON_REF_PIN,
    };
    GpioConfig button_ref_config = {
        .mode = GPIO_MODE_OUT_PP,
        .pull = GPIO_PULL_NONE,
        .speed = GPIO_SPEED_LO,
        .alt_func = GPIO_AF_0_NONE,
    };
    mHalGpio_Init(button_ref, &button_ref_config);
    mHalGpio_Write(button_ref, GPIO_STATE_HIGH);

    return Drawer_Init(&app_drawer, &drawer_config);
}

DrawerStatus DrawerApp_StateMachine(void) {
    return Drawer_Statemachine(app_drawer);
}

#ifdef DRAWER_DEBUG
Uart DrawerApp_GetUart(void) {
    if (app_drawer) {
        return Drawer_GetUart(app_drawer);
    }
    return NULL;
}
#endif // DRAWER_DEBUG

