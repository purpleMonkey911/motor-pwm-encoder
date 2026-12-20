/**
 * @file motor-gobilda-5203.c
 * 
 * @brief Gobilda 5203 series motor device driver and API
 *        The 5203 motor operation is governed by a PWM-based motor controller.
 *        It operates in a range of 1050 to 1950 microseconds pulse width
 *        such that:
 *        - 1050us is full speed clockwise
 *        - 1500us is stopped
 *        - 1950us is full speed counter-clockwise
 * 
 *        The 5203 also contains a 2-output quadrature encoder that can provide
 *        position feedback to the host.
 * 
 * @copyright Copyright © 2026 Purple Monkey Software. All rights reserved.
 */

#include <stdlib.h>
#include "encoder2.h"
#include "motor-gobilda-5203.h"

// Gobilda 5203 PWM values
#define MOTOR_GOBILDA_5203_PULSE_WIDTH_US_MIN   1050
#define MOTOR_GOBILDA_5203_PULSE_WIDTH_US_MAX   1950
#define MOTOR_GOBILDA_5203_PULSE_WIDTH_US_STOP  1500
#define MOTOR_GOBILDA_5203_PULSE_RANGE   ((MOTOR_GOBILDA_5203_PULSE_WIDTH_US_MAX - MOTOR_GOBILDA_5203_PULSE_WIDTH_US_MIN)/2)

#define US_PER_SEC  1000000UL

struct _motor_gobilda_5203 {
    Pwm pwm;
    Encoder2 encoder;
};

MotorGobilda5203Status MotorGobilda5203_Init(MotorGobilda5203* pMotor, const MotorGobilda5203Config* config) {
    if (!pMotor || !config) {
        return MOTOR_GOBILDA_5203_STATUS_ERROR_INVALID_PARAM;
    }

    // The PWM period must be long enough to hold the longest pulse (e.g. 50 Hz)
    uint32_t pwm_freq_hz = config->pwm_config.output_freq_hz;
    if ((pwm_freq_hz == 0) || ((US_PER_SEC / pwm_freq_hz) < MOTOR_GOBILDA_5203_PULSE_WIDTH_US_MAX)) {
        return MOTOR_GOBILDA_5203_STATUS_ERROR_INVALID_PARAM;
    }

    MotorGobilda5203 motor = (MotorGobilda5203)calloc(1, sizeof(_motor_gobilda_5203_t));
    if (!motor) {
        return MOTOR_GOBILDA_5203_STATUS_ERROR;
    }
    // configure and init PWM
    if (Pwm_Init(&motor->pwm, &config->pwm_config) != PWM_STATUS_OK) {
        free(motor);
        return MOTOR_GOBILDA_5203_STATUS_ERROR_PWM;
    }

    // Send neutral so the motor controller arms in the stopped state
    MotorGobilda5203Status status = MotorGobilda5203_Stop(motor);
    if (status != MOTOR_GOBILDA_5203_STATUS_OK) {
        Pwm_DeInit(&motor->pwm);
        free(motor);
        return status;
    }

    // configure and init encoder
    if (Encoder2_Init(&motor->encoder, &config->encoder_config) != ENCODER2_STATUS_OK) {
        Pwm_DeInit(&motor->pwm);
        free(motor);
        return MOTOR_GOBILDA_5203_STATUS_ERROR_ENCODER;
    }

    *pMotor = motor;
    return MOTOR_GOBILDA_5203_STATUS_OK;
}

MotorGobilda5203Status MotorGobilda5203_DeInit(MotorGobilda5203* pMotor) {
    if (!pMotor || !*pMotor) {
        return MOTOR_GOBILDA_5203_STATUS_ERROR_INSTANCE;
    }
    MotorGobilda5203 motor = *pMotor;

    // Run every step even if an earlier one fails; report the first failure
    MotorGobilda5203Status status = MotorGobilda5203_Stop(motor);

    if ((Pwm_DeInit(&motor->pwm) != PWM_STATUS_OK) &&
        (status == MOTOR_GOBILDA_5203_STATUS_OK)) {
        status = MOTOR_GOBILDA_5203_STATUS_ERROR_PWM;
    }

    if ((Encoder2_DeInit(&motor->encoder) != ENCODER2_STATUS_OK) &&
        (status == MOTOR_GOBILDA_5203_STATUS_OK)) {
        status = MOTOR_GOBILDA_5203_STATUS_ERROR_ENCODER;
    }

    free(motor);
    *pMotor = NULL;
    return status;
}

MotorGobilda5203Status MotorGobilda5203_SetPulseWidthUs(MotorGobilda5203 motor, uint32_t pulse_width) {
    if (!motor) {
        return MOTOR_GOBILDA_5203_STATUS_ERROR_INSTANCE;
    }
    if ((pulse_width < MOTOR_GOBILDA_5203_PULSE_WIDTH_US_MIN) ||
        (pulse_width > MOTOR_GOBILDA_5203_PULSE_WIDTH_US_MAX)) {
        return MOTOR_GOBILDA_5203_STATUS_ERROR_INVALID_PARAM;
    }

    if (Pwm_SetPulseWidth(motor->pwm, pulse_width) != PWM_STATUS_OK) {
        return MOTOR_GOBILDA_5203_STATUS_ERROR_PWM;
    }
    return MOTOR_GOBILDA_5203_STATUS_OK;
}

MotorGobilda5203Status MotorGobilda5203_Start(MotorGobilda5203 motor, MotorGobilda5203Direction direction,
    float power_pct) {
    if (!motor) {
        return MOTOR_GOBILDA_5203_STATUS_ERROR_INSTANCE;
    }
    if ((power_pct < 0.0f) || (power_pct > 100.0f)) {
        return MOTOR_GOBILDA_5203_STATUS_ERROR_INVALID_PARAM;
    }
    if ((direction != MOTOR_GOBILDA_5203_DIRECTION_CW) &&
        (direction != MOTOR_GOBILDA_5203_DIRECTION_CCW)) {
        return MOTOR_GOBILDA_5203_STATUS_ERROR_INVALID_PARAM;
    }

    float offset_us = (float)MOTOR_GOBILDA_5203_PULSE_RANGE * (power_pct / 100.0f);
    float pulse_us  = (direction == MOTOR_GOBILDA_5203_DIRECTION_CCW)
                    ? (float)MOTOR_GOBILDA_5203_PULSE_WIDTH_US_STOP + offset_us
                    : (float)MOTOR_GOBILDA_5203_PULSE_WIDTH_US_STOP - offset_us;

    // Round to the nearest microsecond rather than truncating
    uint32_t pulse_width = (uint32_t)(pulse_us + 0.5f);
    return MotorGobilda5203_SetPulseWidthUs(motor, pulse_width);
}

MotorGobilda5203Status MotorGobilda5203_Stop(MotorGobilda5203 motor) {
    return MotorGobilda5203_SetPulseWidthUs(motor, MOTOR_GOBILDA_5203_PULSE_WIDTH_US_STOP);
}

MotorGobilda5203Status MotorGobilda5203_GetEncoderCount(MotorGobilda5203 motor, uint32_t* count) {
    if (!motor) {
        return MOTOR_GOBILDA_5203_STATUS_ERROR_INSTANCE;
    }
    if (!count) {
        return MOTOR_GOBILDA_5203_STATUS_ERROR_INVALID_PARAM;
    }
    if (Encoder2_GetCount(motor->encoder, count) != ENCODER2_STATUS_OK) {
        return MOTOR_GOBILDA_5203_STATUS_ERROR_ENCODER;
    }
    return MOTOR_GOBILDA_5203_STATUS_OK;
}

MotorGobilda5203Status MotorGobilda5203_GetPosition(MotorGobilda5203 motor, int32_t* position) {
    if (!motor) {
        return MOTOR_GOBILDA_5203_STATUS_ERROR_INSTANCE;
    }
    if (!position) {
        return MOTOR_GOBILDA_5203_STATUS_ERROR_INVALID_PARAM;
    }
    if (Encoder2_GetPosition(motor->encoder, position) != ENCODER2_STATUS_OK) {
        return MOTOR_GOBILDA_5203_STATUS_ERROR_ENCODER;
    }
    return MOTOR_GOBILDA_5203_STATUS_OK;
}

MotorGobilda5203Status MotorGobilda5203_ResetPosition(MotorGobilda5203 motor) {
    if (!motor) {
        return MOTOR_GOBILDA_5203_STATUS_ERROR_INSTANCE;
    }
    if (Encoder2_ResetPosition(motor->encoder) != ENCODER2_STATUS_OK) {
        return MOTOR_GOBILDA_5203_STATUS_ERROR_ENCODER;
    }
    return MOTOR_GOBILDA_5203_STATUS_OK;
}
