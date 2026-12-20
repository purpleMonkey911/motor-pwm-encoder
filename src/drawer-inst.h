/**
 * @file drawer-inst.h
 *
 * @brief drawer instance for the app.
 *        Owns the application's single Drawer instance, built from the pin,
 *        Timer and UART assignments in app_config.h, and exposes a thin
 *        wrapper API so main() never handles the Drawer handle directly.
 *
 * @copyright Copyright © 2026 Purple Monkey Software. All rights reserved.
 */

#ifndef __DRAWER_INST_H__
#define __DRAWER_INST_H__

#include "drawer.h"

/**
 * @brief Initialize the application's Drawer instance
 *
 *        Drives the button reference pin high, then initializes the Drawer
 *        (motor PWM, encoder, button interrupt and, with DRAWER_DEBUG, the
 *        debug UART). The Drawer starts in its arming state and homes itself
 *        from DrawerApp_StateMachine().
 *
 * @note mHalTimer_SystemTimerInit() must be called before this function;
 *       the arming timer is started during initialization.
 *
 * @note If initialization fails, the Drawer instance stays NULL and
 *       DrawerApp_StateMachine() returns DRAWER_STATUS_ERROR on every call.
 *
 * @return DRAWER_STATUS_OK if initialization is successful, otherwise
 *         DRAWER_STATUS_ERROR.
 */
extern DrawerStatus DrawerApp_Init(void);

/**
 * @brief Run one pass of the application's Drawer state machine
 *
 *        Call continuously from the main loop. Each call is non-blocking and
 *        advances arming, homing, button handling and open/close motion.
 *
 * @return Current Drawer status (see Drawer_Statemachine()):
 *         - DRAWER_STATUS_IDLE   waiting for a command or button press
 *         - DRAWER_STATUS_HOMING arming or homing in progress
 *         - DRAWER_STATUS_BUSY   opening or closing
 *         - DRAWER_STATUS_DONE   homing, open or close just completed
 *         - DRAWER_STATUS_ERROR  Drawer not initialized, or latched in the
 *                                error state (recover with Drawer_CmdHome())
 */
extern DrawerStatus DrawerApp_StateMachine(void);

#ifdef DRAWER_DEBUG
/**
 * @brief Get the debug UART used by the application's Drawer
 *
 *        main() passes this to mHalUart_StateMachine() so queued debug
 *        messages are transmitted.
 *
 * @note Only available when DRAWER_DEBUG is defined.
 *
 * @return Debug UART instance, or NULL if the Drawer is not initialized.
 */
extern Uart DrawerApp_GetUart(void);
#endif // DRAWER_DEBUG

#endif // __DRAWER_INST_H__
