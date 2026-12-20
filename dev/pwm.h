/**
 * @file pwm.h
 * 
 * @brief  PWM device driver and API
 * 
 * @copyright Copyright © 2026 Purple Monkey Software. All rights reserved.
 */

#ifndef __PWM_H__
#define __PWM_H__

#include <stdint.h>

#include "mhal_gpio.h"
#include "mhal_timer.h"

typedef struct _pwm _pwm_t;
typedef _pwm_t* Pwm;

typedef enum {
    PWM_STATUS_ERROR_INSTANCE      = -3,
    PWM_STATUS_ERROR_INVALID_PARAM = -2,
    PWM_STATUS_ERROR               = -1,
    PWM_STATUS_OK                  = 0,
} PwmStatus;

typedef struct {
    Gpio         control;            // GPIO pin for control signal
    GpioAltFunc  control_alt_func;   // Alternate function for GPIO must match the timer_index and timer_channel selected
    TimerIndex   timer_index;        // Timer index used for PWM
    TimerChannel timer_channel;      // Timer channel used for PWM
    uint32_t     input_freq_hz;      // Frequency in Hz for the PWM input
    uint32_t     output_freq_hz;     // Frequency in Hz for the PWM output
} PwmConfig;

/**
 * @brief Initialize the Pwm instance
 * 
 * @param [out] pPwm Pointer to the Pwm instance
 * @param [in] config Configuration for the Pwm
 * 
 * @return PWM_STATUS_OK if initialization is successful, otherwise
 *         an error.
 */
extern PwmStatus Pwm_Init(Pwm* pPwm, const PwmConfig* config);

/**
 * @brief Deinitialize the Pwm instance
 * 
 * @param [out] pPwm Pointer to the Pwm instance
 * 
 * @return PWM_STATUS_OK if deinitialization is successful, otherwise
 *         an error.
 */
extern PwmStatus Pwm_DeInit(Pwm* pPwm);

/**
 * @brief Set the pulse width (us) of the Pwm instance
 * 
 * @param [in] pwm            Pwm instance
 * @param [in] pulse_width_us value to set
 * 
 * @return PWM_STATUS_OK if the duty cycle is set successfully, otherwise
 *         an error.
 */
extern PwmStatus Pwm_SetPulseWidth(Pwm pwm, uint32_t pulse_width_us);

/**
 * @brief Set the duty cycle of the Pwm instance
 * 
 * @param [in] pwm            Pwm instance
 * @param [in] duty_cycle_pct value to set
 * 
 * @note the duty_cycle has a min and max of 0% and 100%, respectively.
 *       However, any application/device driver that inherits this
 *       driver should check the limits specific to that application/
 *       device.
 * 
 * @return PWM_STATUS_OK if the duty cycle is set successfully, otherwise
 *         an error.
 */
extern PwmStatus Pwm_SetDutyCycle(Pwm pwm, float duty_cycle_pct);

#endif // __PWM_H__