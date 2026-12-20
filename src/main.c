/**
 * @file           : main.c
 * @brief          : Entry point for motor-pwm-encoder application
 * 
 * @copyright Copyright © 2026 Purple Monkey Software. All rights reserved.
 * 
 */

#include "drawer-inst.h"
#include "system_init.h"

#ifdef DRAWER_DEBUG
  #include "mhal_uart.h"
#endif // DRAWER_DEBUG


/**
 * @brief  The application entry point.
 * @retval int
 */
int main(void)
{
    system_init();
    mHalTimer_SystemTimerInit();


    // initialize Drawer instance
    DrawerApp_Init();

    while(1) {
#ifdef DRAWER_DEBUG
        mHalUart_StateMachine(DrawerApp_GetUart());
#endif // DRAWER_DEBUG

        DrawerApp_StateMachine();
    }

    // should never reach here

    return 0;
}
