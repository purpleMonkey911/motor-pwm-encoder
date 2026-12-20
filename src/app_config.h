/**
 * @file app_config.h
 * @brief Application parameters
 *
 * @copyright Copyright © 2026 Purple Monkey Software. All rights reserved.
 *
 */

#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include "mhal_gpio.h"

// Drawer configuration
// PWM configuration
#define DRAWER_PWM_GPIO_PORT           GPIO_PORT_A
#define DRAWER_PWM_GPIO_PIN            GPIO_PIN10
#define DRAWER_PWM_GPIO_ALT_FUNC       GPIO_AF_6_TIM1
#define DRAWER_PWM_TIMER_INDEX         TIMER_INDEX_1
#define DRAWER_PWM_TIMER_CHANNEL       TIMER_CHANNEL_3
#define DRAWER_PWM_INPUT_FREQ_HZ       2000000
#define DRAWER_PWM_OUTPUT_FREQ_HZ      50
// encoder configuration
#define DRAWER_ENC_GPIO_PORT           GPIO_PORT_B
#define DRAWER_ENC_GPIO_PIN_CHA        GPIO_PIN6
#define DRAWER_ENC_GPIO_PIN_CHB        GPIO_PIN7
#define DRAWER_ENC_GPIO_ALT_FUNC       GPIO_AF_2_TIM4
#define DRAWER_ENC_TIMER_INDEX         TIMER_INDEX_4
#define DRAWER_ENC_TIMER_CHAN_A        TIMER_CHANNEL_1
#define DRAWER_ENC_TIMER_CHAN_B        TIMER_CHANNEL_2
// motion configuration
#define DRAWER_POWER_PCT       15.0f

// Drawer button configuration
#define DRAWER_BUTTON_GPIO_PORT GPIO_PORT_C
#define DRAWER_BUTTON_GPIO_PIN  GPIO_PIN3
#define DRAWER_BUTTON_REF_PORT  GPIO_PORT_C
#define DRAWER_BUTTON_REF_PIN   GPIO_PIN2


// Debug UART configuration
#ifdef DRAWER_DEBUG
  #define DRAWER_DEBUG_UART_GPIO_PORT              GPIO_PORT_C
  #define DRAWER_DEBUG_UART_GPIO_PIN_TX            GPIO_PIN4
  #define DRAWER_DEBUG_UART_GPIO_PIN_RX            GPIO_PIN5
  #define DRAWER_DEBUG_UART_GPIO_ALT_FUNC          GPIO_AF_7_USART1
  #define DRAWER_DEBUG_UART_INDEX                  UART_INDEX_1
  #define DRAWER_DEBUG_UART_BAUD                   UART_BAUD_115200
  #define DRAWER_DEBUG_UART_DATA_BITS              UART_DATA_BITS_8
  #define DRAWER_DEBUG_UART_STOP_BITS              UART_STOP_BITS_1
  #define DRAWER_DEBUG_UART_PARITY_BITS            UART_PARITY_BITS_NONE
  #define DRAWER_DEBUG_UART_XFER                   UART_XFER_FULL_DUPLEX
  #define DRAWER_DEBUG_UART_HW_FLOW_CTRL           UART_HW_FLOW_CTRL_NONE
  #define DRAWER_DEBUG_UART_RING_BUFFER_SIZE_BYTES 128
#endif // DRAWER_DEBUG

#endif // APP_CONFIG_H
