/**
 * @file encoder2.h
 * 
 * @brief Device driver and API for a 2-phase quadrature encoder (ChA and ChB).
 *
 * @copyright Copyright © 2026 Purple Monkey Software. All rights reserved.
 */ 

#ifndef __ENCODER2_H__
#define __ENCODER2_H__

#include "mhal_gpio.h"
#include "mhal_status.h"
#include "mhal_timer.h"

typedef struct _encoder2 _encoder2_t;
typedef _encoder2_t* Encoder2;

typedef struct {
    Gpio         gpioA;           // GPIO for chanA
    GpioAltFunc  gpioA_alt_func;  // Alternate function for GPIO must match the timer_index and timer_channel selected
    Gpio         gpioB;           // GPIO for chanB
    GpioAltFunc  gpioB_alt_func;  // Alternate function for GPIO must match the timer_index and timer_channel selected
    TimerIndex   timer_index;     // Timer index used for Encoder
    TimerChannel chanA;           // Timer channel for chanA
    TimerChannel chanB;           // Timer channel for chanB
} Encoder2Config;

typedef enum {
    ENCODER2_STATUS_ERROR_INSTANCE      = -3,
    ENCODER2_STATUS_ERROR_INVALID_PARAM = -2,
    ENCODER2_STATUS_ERROR               = -1,
    ENCODER2_STATUS_OK                  = 0,
} Encoder2Status;

/**
 * @brief Initialize encoder driver.
 *
 * @param [out] pEncoder   pointer to Encoder2 instance
 * @param [in]  config     pointer to Encoder2 configuration
 * 
 * @return ENCODER2_STATUS_OK on success, else Encoder2 error code
 */
extern Encoder2Status Encoder2_Init(Encoder2* pEncoder, const Encoder2Config* config);

/**
 * @brief Deinitialize Encoder2 instance
 * 
 * @param [in,out] pEncoder pointer to Encoder2 instance; set to NULL on return
 * 
 * @return ENCODER2_STATUS_OK if successful
 */
extern Encoder2Status Encoder2_DeInit(Encoder2* pEncoder);

/**
 * @brief Get encoder count.
 *
 * @param [in]  encoder  Encoder2 instance
 * @param [out] count    encoder count
 *
 * @return ENCODER2_STATUS_OK on success, else Encoder2Status error code
 */
extern Encoder2Status Encoder2_GetCount(Encoder2 encoder, uint32_t* count);

/**
 * @brief Get the accumulated signed encoder position.
 *
 * @param [in]  encoder   Encoder2 instance
 * @param [out] position  position in encoder counts since init or the last
 *                        Encoder2_ResetPosition(); negative for reverse motion
 *
 * @note The position is accumulated in software from the 16-bit hardware
 *       counter. Call this often enough that the encoder moves fewer than
 *       32768 counts between calls, otherwise the direction of a wrap is
 *       misread.
 *
 * @note Not reentrant: do not call for the same instance from both an ISR
 *       and the main loop.
 *
 * @return ENCODER2_STATUS_OK on success, else Encoder2Status error code
 */
extern Encoder2Status Encoder2_GetPosition(Encoder2 encoder, int32_t* position);

/**
 * @brief Reset the accumulated encoder position to zero.
 *
 * @param [in] encoder  Encoder2 instance
 *
 * @note Does not change the hardware counter, so Encoder2_GetCount() is
 *       unaffected.
 *
 * @return ENCODER2_STATUS_OK on success, else Encoder2Status error code
 */
extern Encoder2Status Encoder2_ResetPosition(Encoder2 encoder);

#endif  // __ENCODER2_H__
