/**
 * @file motor-gobilda-5203.h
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

#ifndef __MOTOR_GOBILDA_5203_H__
#define __MOTOR_GOBILDA_5203_H__

#include "encoder2.h"
#include "pwm.h"

typedef struct _motor_gobilda_5203 _motor_gobilda_5203_t;
typedef _motor_gobilda_5203_t* MotorGobilda5203;

/**
 * @brief Gobilda 5203 configuration
 *
 * @note The PWM and the encoder must use different Timers. Encoder mode takes
 *       over its whole Timer, so Encoder2_Init() fails if the PWM is already
 *       on that Timer.
 *
 * @note pwm_config.output_freq_hz must give a period of at least 1950us
 *       (i.e. <= 512 Hz); 50 Hz is typical for this motor controller.
 */
typedef struct {
    PwmConfig      pwm_config;      // PWM output to the motor controller
    Encoder2Config encoder_config;  // Quadrature encoder input; Timer must differ from pwm_config.timer_index
} MotorGobilda5203Config;

typedef enum {
    MOTOR_GOBILDA_5203_DIRECTION_CW  = 0, // Clockwise direction
    MOTOR_GOBILDA_5203_DIRECTION_CCW = 1, // Counter-clockwise direction
} MotorGobilda5203Direction;

typedef enum {
    MOTOR_GOBILDA_5203_STATUS_ERROR_ENCODER       = -5, // encoder driver failed
    MOTOR_GOBILDA_5203_STATUS_ERROR_PWM           = -4, // PWM driver failed
    MOTOR_GOBILDA_5203_STATUS_ERROR_INSTANCE      = -3, // NULL motor instance
    MOTOR_GOBILDA_5203_STATUS_ERROR_INVALID_PARAM = -2, // argument out of range or NULL
    MOTOR_GOBILDA_5203_STATUS_ERROR               = -1, // other failure (e.g. out of memory)
    MOTOR_GOBILDA_5203_STATUS_OK                  = 0,
} MotorGobilda5203Status;

/**
 * @brief Initialize the Gobilda 5203 instance
 * 
 * @param [out] pMotor Pointer to the motor instance
 * @param [in] config Configuration for the motor
 * 
 * @return MOTOR_GOBILDA_5203_STATUS_OK if initialization is successful, otherwise
 *         an error.
 */
extern MotorGobilda5203Status MotorGobilda5203_Init(MotorGobilda5203* pMotor, const MotorGobilda5203Config* config);

/**
 * @brief Deinitialize the Gobilda 5203 instance
 * 
 * @param [in,out] pMotor Pointer to the motor instance; set to NULL on return
 *
 * @note Sends the stop pulse, then shuts down the PWM and the encoder. All
 *       steps run even if one fails, and the instance is always freed.
 * 
 * @return MOTOR_GOBILDA_5203_STATUS_OK if deinitialization is successful,
 *         otherwise the first error encountered.
 */
extern MotorGobilda5203Status MotorGobilda5203_DeInit(MotorGobilda5203* pMotor);

/**
 * @brief Set the pulse width for the Gobilda 5203
 * 
 * @param [in] motor Pointer to the motor instance
 * @param [in] pulse_width Pulse width in microseconds
 * 
 * @return MOTOR_GOBILDA_5203_STATUS_OK if successful, otherwise an error.
 */
extern MotorGobilda5203Status MotorGobilda5203_SetPulseWidthUs(MotorGobilda5203 motor, uint32_t pulse_width);

/**
 * @brief Start the Gobilda 5203 with specified direction and power percentage
 * 
 * @param [in] motor Pointer to the motor instance
 * @param [in] direction Direction of rotation (clockwise or counter-clockwise)
 * @param [in] power_pct Power percentage (0.0 to 100.0)
 * 
 * @return MOTOR_GOBILDA_5203_STATUS_OK if successful, otherwise an error.
 */
extern MotorGobilda5203Status MotorGobilda5203_Start(MotorGobilda5203 motor,
    MotorGobilda5203Direction direction, float power_pct);

/**
 * @brief Stop the Gobilda 5203
 * 
 * @param [in] motor Pointer to the motor instance
 * 
 * @return MOTOR_GOBILDA_5203_STATUS_OK if successful, otherwise an error.
 */
extern MotorGobilda5203Status MotorGobilda5203_Stop(MotorGobilda5203 motor);

/**
 * @brief Get the current encoder count from the Gobilda 5203
 * 
 * @param [in] motor Pointer to the motor instance
 * @param [out] count Pointer to store the encoder count
 * 
 * @return MOTOR_GOBILDA_5203_STATUS_OK if successful, otherwise an error.
 */
extern MotorGobilda5203Status MotorGobilda5203_GetEncoderCount(MotorGobilda5203 motor, uint32_t* count);

/**
 * @brief Get the accumulated signed encoder position of the Gobilda 5203
 *
 * @param [in]  motor     Motor instance
 * @param [out] position  position in encoder counts since init or the last
 *                        MotorGobilda5203_ResetPosition()
 *
 * @note See Encoder2_GetPosition(): call often enough that the encoder moves
 *       fewer than 32768 counts between calls.
 *
 * @return MOTOR_GOBILDA_5203_STATUS_OK if successful, otherwise an error.
 */
extern MotorGobilda5203Status MotorGobilda5203_GetPosition(MotorGobilda5203 motor, int32_t* position);

/**
 * @brief Reset the accumulated encoder position of the Gobilda 5203 to zero
 *
 * @param [in] motor  Motor instance
 *
 * @return MOTOR_GOBILDA_5203_STATUS_OK if successful, otherwise an error.
 */
extern MotorGobilda5203Status MotorGobilda5203_ResetPosition(MotorGobilda5203 motor);

#endif // __MOTOR_GOBILDA_5203_H__
