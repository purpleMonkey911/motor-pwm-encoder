/**
 * @file encoder2.c
 * 
 * @brief Device driver and API for a 2-phase quadrature encoder (ChA and ChB).
 *
 * @copyright Copyright © 2026 Purple Monkey Software. All rights reserved.
 *
 */

#include <stdlib.h>

#include "encoder2.h"

// Must stay 0xFFFF: Encoder2_GetPosition() relies on the counter wrapping
// modulo 2^16 to compute signed deltas.
#define ENCODER2_PERIOD    0xFFFF

struct _encoder2 {
    Gpio         gpioA;         // GPIO for chanA
    Gpio         gpioB;         // GPIO for chanB
    TimerIndex   timer_index;   // Timer index used for Encoder
    TimerChannel chanA;         // Timer channel for chanA
    TimerChannel chanB;         // Timer channel for chanB
    uint16_t     last_raw;      // Counter value at last position update
    int32_t      position;      // Accumulated signed position in counts
};

Encoder2Status Encoder2_Init(Encoder2* pEncoder, const Encoder2Config* config) {
    if (!pEncoder || !config) {
        return ENCODER2_STATUS_ERROR_INVALID_PARAM;
    }

    // NOTE: STM32 implementation of 2-output encoder requires chanA and chanB
    //       to be allocated to TIMER_CHANNEL_1 and TIMER_CHANNEL_2, respectively.
    if ((config->chanA != TIMER_CHANNEL_1) || (config->chanB != TIMER_CHANNEL_2)) {
        return ENCODER2_STATUS_ERROR_INVALID_PARAM;
    }

    // set up GPIO
    GpioConfig gpio_configA = {
        .mode = GPIO_MODE_ALT_PP,
        .pull = GPIO_PULL_UP,
        .speed = GPIO_SPEED_LO,
        .alt_func = config->gpioA_alt_func,
    };
    GpioConfig gpio_configB = {
        .mode = GPIO_MODE_ALT_PP,
        .pull = GPIO_PULL_UP,
        .speed = GPIO_SPEED_LO,
        .alt_func = config->gpioB_alt_func,
    };
    if ((mHalGpio_Init(config->gpioA, &gpio_configA) != MHAL_STATUS_OK) ||
       (mHalGpio_Init(config->gpioB, &gpio_configB) != MHAL_STATUS_OK)) {
        return ENCODER2_STATUS_ERROR;
    }

    Encoder2 encoder = calloc(1, sizeof(_encoder2_t));
    if (!encoder) {
        return ENCODER2_STATUS_ERROR;
    }

    encoder->gpioA       = config->gpioA;
    encoder->gpioB       = config->gpioB;
    encoder->timer_index = config->timer_index;
    encoder->chanA       = config->chanA;
    encoder->chanB       = config->chanB;

    if (mHalTimer_InitEncoder2(encoder->timer_index, encoder->chanA,
        encoder->chanB, ENCODER2_PERIOD) != MHAL_STATUS_OK) {
        free(encoder);
        return ENCODER2_STATUS_ERROR;
    }

    if (mHalTimer_StartEncoder2(encoder->timer_index) != MHAL_STATUS_OK) {
        // Release the timer and don't hand back a half-initialized instance
        mHalTimer_DeInit(encoder->timer_index);
        free(encoder);
        return ENCODER2_STATUS_ERROR;
    }

    // The counter starts at 0 after init, matching last_raw = 0 and
    // position = 0 from calloc(), so any movement from here on is counted.
    *pEncoder = encoder;
    return ENCODER2_STATUS_OK;
}

Encoder2Status Encoder2_DeInit(Encoder2* pEncoder) {
    if (!pEncoder || !*pEncoder) {
        return ENCODER2_STATUS_ERROR_INSTANCE;
    }

    Encoder2 encoder = *pEncoder;

    mHalStatus status = mHalTimer_StopEncoder2(encoder->timer_index);
    if (status == MHAL_STATUS_OK) {
        status = mHalTimer_DeInit(encoder->timer_index);
    }

    // Free the instance regardless so the caller never holds a dangling handle
    free(encoder);
    *pEncoder = NULL;

    return (status == MHAL_STATUS_OK) ? ENCODER2_STATUS_OK : ENCODER2_STATUS_ERROR;
}

Encoder2Status Encoder2_GetCount(Encoder2 encoder, uint32_t* count) {
    if (!encoder) {
        return ENCODER2_STATUS_ERROR_INSTANCE;
    }
    if (!count) {
        return ENCODER2_STATUS_ERROR_INVALID_PARAM;
    }

    if (mHalTimer_GetCounter(encoder->timer_index, count) != MHAL_STATUS_OK) {
        return ENCODER2_STATUS_ERROR;
    }
    return ENCODER2_STATUS_OK;
}

Encoder2Status Encoder2_GetPosition(Encoder2 encoder, int32_t* position) {
    if (!encoder) {
        return ENCODER2_STATUS_ERROR_INSTANCE;
    }
    if (!position) {
        return ENCODER2_STATUS_ERROR_INVALID_PARAM;
    }

    uint32_t raw;
    if (mHalTimer_GetCounter(encoder->timer_index, &raw) != MHAL_STATUS_OK) {
        return ENCODER2_STATUS_ERROR;
    }

    // Modulo-2^16 difference cast to int16_t gives the signed change, even
    // across counter wrap, as long as |change| < 32768 counts between calls.
    int16_t delta = (int16_t)((uint16_t)raw - encoder->last_raw);
    encoder->last_raw  = (uint16_t)raw;
    encoder->position += delta;

    *position = encoder->position;
    return ENCODER2_STATUS_OK;
}

Encoder2Status Encoder2_ResetPosition(Encoder2 encoder) {
    if (!encoder) {
        return ENCODER2_STATUS_ERROR_INSTANCE;
    }

    uint32_t raw;
    if (mHalTimer_GetCounter(encoder->timer_index, &raw) != MHAL_STATUS_OK) {
        return ENCODER2_STATUS_ERROR;
    }

    encoder->last_raw = (uint16_t)raw;
    encoder->position = 0;
    return ENCODER2_STATUS_OK;
}
