/**
 * @file drawer.h
 * 
 * @brief drawer device driver and API.
 *        A "darwer" consists of a motor (Gobilda 5203), motor controller
 *        (Gobilda 1x20A) and a button.
 *        The drawer will:
 *          - initialize and configure its motor
 *          - home the motor
 *          - accept and execute commands to open and close
 *          - provide a button to trigger opening and closing
 * 
 *        For this application, counterclockwise (CCW) motion is considered
 *        the "open" position and clockwise (CW) motion is considered the
 *        "closed" position.
 * 
 * @note The way the drawer is designed, the Gobilda 5203 is mounted such that
 *       encoder count 0 is the closed position with CCW motion will open the
 *       drawer.  This means that encoder count will rollunder when we get to
 *       the open position.  So we account for this by offsetting the encoder
 *       count by a constant value so that encoder counts stay within the
 *       16-bit range of 0 to 65535 (see Drawer_GetMotorEncoderCount()).
 * 
 * @copyright Copyright © 2026 Purple Monkey Software. All rights reserved.
 */

#ifndef __DRAWER_H__
#define __DRAWER_H__

#include "mhal_gpio.h"
#include "motor-gobilda-5203.h"
#ifdef DRAWER_DEBUG
#include "mhal_uart.h"
#endif // DRAWER_DEBUG

typedef enum {
    DRAWER_STATUS_ERROR    = -1,
    DRAWER_STATUS_OK       = 0,   // Drawer command accepted
    DRAWER_STATUS_IDLE     = 0,   // Drawer is idle, waiting for command
    DRAWER_STATUS_HOMING   = 1,
    DRAWER_STATUS_BUSY     = 2,   // Drawer is executing a command
    DRAWER_STATUS_DONE     = 3,   // Drawer has completed processing commands
} DrawerStatus;

typedef enum {
    DRAWER_SHELF_STATUS_UNKNOWN = 0,
    DRAWER_SHELF_STATUS_CLOSED  = 1,
    DRAWER_SHELF_STATUS_CLOSING = 2,
    DRAWER_SHELF_STATUS_OPEN    = 3,
    DRAWER_SHELF_STATUS_OPENING = 4,
} DrawerShelfStatus;

typedef struct {
    MotorGobilda5203Config motor_config;
    float power_pct;                // Power percentage for the motor motion
    Gpio button;
#ifdef DRAWER_DEBUG
    UartConfig debug_config;
#endif // DRAWER_DEBUG
} DrawerConfig;

typedef struct __drawer _drawer_t;
typedef _drawer_t* Drawer;

/**
 * @brief Initialize the Drawer instance
 * 
 * @param [out] pDrawer Pointer to the Drawer instance
 * @param [in] config Configuration for the Drawer
 * 
 * @return DRAWER_STATUS_OK if initialization is successful, otherwise an error.
 */
extern DrawerStatus Drawer_Init(Drawer* pDrawer, const DrawerConfig* config);

/**
 * @brief Deinitialize the Drawer instance
 * 
 * @param [out] pDrawer Pointer to the Drawer instance
 * 
 * @return DRAWER_STATUS_OK if deinitialization is successful, otherwise an error.
 */
extern DrawerStatus Drawer_DeInit(Drawer* pDrawer);

/**
 * @brief Drawer state machine to home and process commands
 * 
 * @param [in] drawer Drawer instance
 * 
 * @return DrawerStatus indicating the current status of the Drawer
 */
extern DrawerStatus Drawer_Statemachine(Drawer drawer);

/**
 * @brief Command to home the drawer
 * 
 * @param [in] drawer Drawer instance
 * 
 * @return DrawerStatus indicating the result of the command
 */
extern DrawerStatus Drawer_CmdHome(Drawer drawer);

/**
 * @brief Command to open the drawer
 * 
 * @param [in] drwwer Drawer instance
 * 
 * @return DrawerStatus indicating the result of the command
 */
extern DrawerStatus Drawer_CmdOpen(Drawer drawer);

/**
 * @brief Command to close the drawer
 * 
 * @param [in] drawer Drawer instance
 * 
 * @return DrawerStatus indicating the result of the command
 */
extern DrawerStatus Drawer_CmdClose(Drawer drawer);

#ifdef DRAWER_DEBUG
/**
 * @brief Get Drawer debug Uart
 * 
 * @param [in] drawer Drawer instance
 * 
 * @return Drawer Uart
 */
extern Uart Drawer_GetUart(Drawer drawer);
#endif // DRAWER_DEBUG

#endif // __DRAWER_H__
