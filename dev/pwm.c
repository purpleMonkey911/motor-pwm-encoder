/**
 * @file pwm.c
 * 
 * @brief PWM device driver and API
 * 
 * @copyright Copyright © 2026 Purple Monkey Software. All rights reserved.
 */

#include <stdlib.h>
#include "pwm.h"

#define DUTY_CYCLE_MIN      0.0f
#define DUTY_CYCLE_MAX      100.0f
#define US_PER_SEC          1000000UL

struct _pwm {
    Gpio         control;             // GPIO pin for control signal
    GpioAltFunc  control_alt_func;    // Alternate function for GPIO must match the timer_index and timer_channel selected
    TimerIndex   timer_index;         // Timer index used for PWM
    TimerChannel timer_channel;       // Timer channel used for PWM
    uint32_t     input_freq_hz;       // Frequency in Hz for the PWM input
    uint32_t     output_freq_hz;      // Frequency in Hz for the PWM output
};

PwmStatus Pwm_Init(Pwm* pPwm, const PwmConfig* config) {
    if (!pPwm || !config || config->output_freq_hz == 0) {
        return PWM_STATUS_ERROR_INVALID_PARAM;
    }

    Pwm pwm = (Pwm)calloc(1, sizeof(_pwm_t));
    if (!pwm) {
        return PWM_STATUS_ERROR;
    }

    pwm->control = config->control;
    pwm->control_alt_func = config->control_alt_func;
    pwm->timer_index = config->timer_index;
    pwm->timer_channel = config->timer_channel;
    pwm->input_freq_hz = config->input_freq_hz;
    pwm->output_freq_hz = config->output_freq_hz;

    // Initialize GPIO for control pin
    GpioConfig gpio_config = {
        .mode = GPIO_MODE_ALT_PP,
        .pull = GPIO_PULL_NONE,
        .speed = GPIO_SPEED_HI,
        .alt_func = pwm->control_alt_func,
    };
    if (mHalGpio_Init(pwm->control, &gpio_config) != MHAL_STATUS_OK) {
        free(pwm);
        return PWM_STATUS_ERROR;
    }

    // Initialize Timer for PWM
    if (mHalTimer_InitPwm(pwm->timer_index, pwm->timer_channel, pwm->input_freq_hz, pwm->output_freq_hz, 0) != MHAL_STATUS_OK) {
        free(pwm);
        return PWM_STATUS_ERROR;
    }

    if (mHalTimer_StartPwm(pwm->timer_index, pwm->timer_channel) != MHAL_STATUS_OK) {
        // Best effort: make sure the channel isn't left partially running and release the timer
        mHalTimer_StopPwm(pwm->timer_index, pwm->timer_channel);
        mHalTimer_DeInit(pwm->timer_index);
        free(pwm);
        return PWM_STATUS_ERROR;
    }

    *pPwm = pwm;
    return PWM_STATUS_OK;       
}

PwmStatus Pwm_DeInit(Pwm* pPwm) {
    if (!pPwm || !*pPwm) {
        return PWM_STATUS_ERROR_INSTANCE;
    }

    Pwm pwm = *pPwm;

    mHalStatus status = mHalTimer_StopPwm(pwm->timer_index, pwm->timer_channel);

    if (status == MHAL_STATUS_OK) {
        // BUSY means another channel on this timer is still in use; leave it running
        status = mHalTimer_DeInit(pwm->timer_index);
        if (status == MHAL_STATUS_BUSY) {
            status = MHAL_STATUS_OK;
        }
    }

    // Free the instance regardless so the caller never holds a dangling handle
    free(pwm);
    *pPwm = NULL;

    return (status == MHAL_STATUS_OK) ? PWM_STATUS_OK : PWM_STATUS_ERROR;
}

PwmStatus Pwm_SetPulseWidth(Pwm pwm, uint32_t pulse_width_us) {
    if (!pwm) {
        return PWM_STATUS_ERROR_INSTANCE;
    }

    // Pulse width cannot exceed one PWM period
    uint32_t period_us = US_PER_SEC / pwm->output_freq_hz;
    if (pulse_width_us > period_us) {
        return PWM_STATUS_ERROR_INVALID_PARAM;
    }

    float duty_cycle_pct = (float)pulse_width_us * US_TO_SEC * pwm->output_freq_hz * 100;

    return Pwm_SetDutyCycle(pwm, duty_cycle_pct);

}

PwmStatus Pwm_SetDutyCycle(Pwm pwm, float duty_cycle_pct) {
    if (!pwm) {
        return PWM_STATUS_ERROR_INSTANCE;
    }
    if (duty_cycle_pct < DUTY_CYCLE_MIN || duty_cycle_pct > DUTY_CYCLE_MAX) {
        return PWM_STATUS_ERROR_INVALID_PARAM;
    }

    // Set PWM duty cycle
    mHalStatus status = mHalTimer_SetPwmDutyCycle(pwm->timer_index, pwm->timer_channel, duty_cycle_pct);
    return (status == MHAL_STATUS_OK) ? PWM_STATUS_OK : PWM_STATUS_ERROR;
}
