/**
 * @file drawer.c
 * 
 * @brief Drawer device driver and API.
 *        A "drawer" consists of a  motor (Gobilda 5203), motor controller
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
 *       encoder count is 0 in the closed position and CCW motion will open the
 *       drawer.  This means that encoder count will rollunder to get to the
 *       open position.  So we account for this by offsetting the encoder count
 *       by a constant value so that encoder counts stay within the 16-bit
 *       range (0 to 65535) (see Drawer_GetServoEncoderCount()).
 *       
 * 
 * @copyright Copyright © 2026 Purple Monkey Software. All rights reserved.
 */

#include <stdlib.h>
#include "app_config.h"
#include "mhal_timer.h"
#include "drawer.h"

#ifdef DRAWER_DEBUG
  #include <stdio.h>
  #include <string.h>
  #include "mhal_gpio.h"
  #include "mhal_uart.h"
  static char msg[128] = {0};
#endif // DRAWER_DEBUG

#define DRAWER_ARMING_TIME_US          3000000  // Hold neutral this long after power-up so the motor controller arms
#define DRAWER_HOMING_WAIT_TIME_US     40000    // Encoder sample interval for stall detection (homing and running)
#define DRAWER_HOMING_SPINUP_US        300000   // Ignore stall detection while the motor gets moving
#define DRAWER_HOMING_TIMEOUT_US       15000000 // Give up on a homing leg after this long (tune to drawer travel)
#define DRAWER_HOMING_STALL_TOLERANCE  2        // Max encoder change per sample that still counts as stalled
#define DRAWER_RUN_TIMEOUT_US          15000000 // Give up on an open/close after this long (tune to drawer travel)
#define DRAWER_RUN_STOP_MARGIN_CNT     50       // Stop this many counts short of each hard stop found by homing
#define DRAWER_BUTTON_DEBOUNCE_US 30000 // Button must read high continuously this long to count as a press

typedef enum {
    DRAWER_STATE_IDLE,           // Drawer is idle, waiting for command
    DRAWER_STATE_ARMING,         // Holding neutral so the motor controller arms before homing
    DRAWER_STATE_HOMING_CCW,     // Drawer is homing counter-clockwise
    DRAWER_STATE_HOMING_CW,      // Drawer is homing clockwise
    DRAWER_STATE_HOMING_RUNNING, // Drawer is homing, running
    DRAWER_STATE_BUTTON_CHECK,   // Drawer is checking button state
    DRAWER_STATE_OPEN,           // Drawer is Open commanded
    DRAWER_STATE_CLOSE,          // Drawer is Close command
    DRAWER_STATE_RUNNING,        // Drawer is running, processing commands (open or close)
    DRAWER_STATE_DONE,           // Drawer has completed processing commands (homing, open, close)
    DRAWER_STATE_ERROR,          // Drawer encountered an error
} DrawerState;

typedef struct {
    volatile DrawerState state;                   // Current state of the drawer state machine
    uint32_t encoder_count;              // Encoder count for the Gobilda 5203 motor
    uint32_t target_count;               // Target encoder count to reach
    uint32_t open_count;                 // Encoder count for the open position
    uint32_t close_count;                // Encoder count for the closed position
    MotorGobilda5203Direction direction; // Direction of the motor movement
    mHalTimerObj timer;                  // Timer object for the drawer state machine
    mHalTimerObj leg_timer;              // Start time of the current motion (spin-up and timeout)
    uint32_t last_count;                 // Encoder count at the previous stall-detection sample
    bool have_last_sample;               // last_count is valid for the current motion
    bool homed;                          // Both end stops found; open/close targets are valid
    mHalTimerObj debounce_timer;         // Timer object for button debounce
    bool debounce_started;               // Debounce timer running for the current button check
} DrawerStateMachine;

typedef struct __drawer {
    DrawerShelfStatus shelf_status;   // Current shelf status
    MotorGobilda5203 motor;           // Gobilda 5203 motor instance
    float power_pct;                  // Power percentage for the servo
    DrawerStateMachine state_machine; // State machine for the drawer
    Gpio button;
#ifdef DRAWER_DEBUG
    Uart debug_uart;
#endif // DRAWER_DEBUG
} _drawer_t;

static void Drawer_ButtonIntrCb(void* ctx) {
    Drawer drawer = (Drawer)ctx;
    if (!drawer) {
        return;
    }
    if (drawer->state_machine.state == DRAWER_STATE_IDLE) {
        drawer->state_machine.state = DRAWER_STATE_BUTTON_CHECK;
    }
}

DrawerStatus Drawer_Init(Drawer* pDrawer, const DrawerConfig* config) {
    if (!pDrawer || !config) {
        return DRAWER_STATUS_ERROR;
    }

    Drawer drawer = (Drawer)calloc(1, sizeof(_drawer_t));
    if (!drawer) {
        return DRAWER_STATUS_ERROR;
    }
    // initialize drawer motor
    MotorGobilda5203Status status = MotorGobilda5203_Init(&drawer->motor, &config->motor_config);
    if (status != MOTOR_GOBILDA_5203_STATUS_OK) {
        free(drawer);
        return DRAWER_STATUS_ERROR;
    }
    drawer->power_pct = config->power_pct;
    drawer->shelf_status = DRAWER_SHELF_STATUS_UNKNOWN;

    // initialize state machine
    // MotorGobilda5203_Init() is already sending neutral; wait for the
    // motor controller to arm before homing
    // NOTE: requires the system timer to be running (mHalTimer_SystemTimerInit()
    //       must be called before Drawer_Init()).
    drawer->state_machine.state = DRAWER_STATE_ARMING;
    mHalTimer_StartTimerObj(&drawer->state_machine.timer);
    drawer->state_machine.encoder_count = 0;
    drawer->state_machine.target_count = 0;
    drawer->state_machine.open_count = 0;
    drawer->state_machine.close_count = 0;
    drawer->state_machine.direction = MOTOR_GOBILDA_5203_DIRECTION_CCW;

    *pDrawer = drawer;

    // initialize drawer button
    drawer->button = config->button;
    GpioConfig button_config = {
        .mode = GPIO_MODE_INTR_RISING,
        .pull = GPIO_PULL_DOWN,
        .speed = GPIO_SPEED_HI,
        .alt_func = GPIO_AF_0_NONE,
    };
    mHalGpio_Init(drawer->button, &button_config);
    mHalGpio_EnableExtInterrupt(drawer->button, 1, Drawer_ButtonIntrCb, drawer);

#ifdef DRAWER_DEBUG
    mHalUart_Init(&drawer->debug_uart, &config->debug_config);
    sprintf(msg, "Drawer initialized!\n");
    mHalUart_SendData(drawer->debug_uart, (uint8_t*)msg, strlen(msg));
#endif // DRAWER_DEBUG

    return DRAWER_STATUS_OK;
}

DrawerStatus Drawer_DeInit(Drawer* pDrawer) {
    if (!pDrawer || !(*pDrawer)) {
        return DRAWER_STATUS_ERROR;
    }

    Drawer drawer = *pDrawer;
    MotorGobilda5203Status status = MotorGobilda5203_DeInit(&drawer->motor);
    if (status != MOTOR_GOBILDA_5203_STATUS_OK) {
        return DRAWER_STATUS_ERROR;
    }

    free(drawer);
    *pDrawer = NULL;

    return DRAWER_STATUS_OK;
}

/**
 * @brief Get the current encoder count from the servo.  The encoder count is
 *        adjusted such that we account for rollover/rollunder.
 * 
 * @param [in] drawer Drawer instance
 * 
 * @return DRAWER_STATUS_OK if successful, otherwise an error.
 */
#define DRAWER_ENCODER_ROLLOVER_CNT (65536) // Encoder rollover count
#define DRAWER_ENCODER_OFFSET_CNT   (20000)
static DrawerStatus Drawer_GetMotorEncoderCount(Drawer drawer) {
    if (!drawer) {
        return DRAWER_STATUS_ERROR;
    }
    MotorGobilda5203Status status = MotorGobilda5203_GetEncoderCount(drawer->motor, &drawer->state_machine.encoder_count);
    if (status != MOTOR_GOBILDA_5203_STATUS_OK) {
        return DRAWER_STATUS_ERROR;
    }
    if (drawer->state_machine.encoder_count < DRAWER_ENCODER_OFFSET_CNT) {
        drawer->state_machine.encoder_count += DRAWER_ENCODER_ROLLOVER_CNT; // Adjust for rollover
    }
    drawer->state_machine.encoder_count -= DRAWER_ENCODER_OFFSET_CNT; // Adjust for offset
    return DRAWER_STATUS_OK;
}

/**
 * @brief Stop the motor and latch the error state. The drawer stays in
 *        DRAWER_STATE_ERROR until Drawer_CmdHome() is called.
 *
 * @param [in] drawer Drawer instance
 * @param [in] reason Short description for the debug log
 */
static void Drawer_EnterError(Drawer drawer, const char* reason) {
    MotorGobilda5203_Stop(drawer->motor);
    drawer->state_machine.homed = false;
    drawer->shelf_status = DRAWER_SHELF_STATUS_UNKNOWN;
    drawer->state_machine.state = DRAWER_STATE_ERROR;
#ifdef DRAWER_DEBUG
    snprintf(msg, sizeof(msg), "ERROR: %s\r\n", reason);
    mHalUart_SendData(drawer->debug_uart, (uint8_t*)msg, strlen(msg));
#else
    (void)reason;
#endif // DRAWER_DEBUG
}

/**
 * @brief Start the motor in a direction and reset the timeout and
 *        stall-detection bookkeeping for this motion.
 *
 * @param [in] drawer     Drawer instance
 * @param [in] direction  Direction to drive
 * @param [in] next_state State to run while the motor is moving
 */
static void Drawer_StartMotion(Drawer drawer, MotorGobilda5203Direction direction, DrawerState next_state) {
    drawer->state_machine.direction = direction;
    drawer->state_machine.have_last_sample = false;
    if (MotorGobilda5203_Start(drawer->motor, direction, drawer->power_pct) != MOTOR_GOBILDA_5203_STATUS_OK) {
        Drawer_EnterError(drawer, "motor start failed");
        return;
    }
    mHalTimer_StartTimerObj(&drawer->state_machine.timer);      // stall sample interval
    mHalTimer_StartTimerObj(&drawer->state_machine.leg_timer);  // spin-up and timeout
    drawer->state_machine.state = next_state;
}

/**
 * @brief Stall detection. Call after reading the encoder; compares against the
 *        previous sample every DRAWER_HOMING_WAIT_TIME_US.
 *
 * @param [in] drawer Drawer instance
 *
 * @return true if the motor has been running past the spin-up window and the
 *         encoder moved no more than DRAWER_HOMING_STALL_TOLERANCE since the
 *         last sample
 */
static bool Drawer_IsStalled(Drawer drawer) {
    if (!mHalTimer_TimerObjElapsed(&drawer->state_machine.timer, DRAWER_HOMING_WAIT_TIME_US)) {
        return false;  // not time for the next sample yet
    }
    mHalTimer_StartTimerObj(&drawer->state_machine.timer);

    uint32_t count = drawer->state_machine.encoder_count;
    int32_t delta = (int32_t)count - (int32_t)drawer->state_machine.last_count;
    bool spun_up = mHalTimer_TimerObjElapsed(&drawer->state_machine.leg_timer, DRAWER_HOMING_SPINUP_US);
    bool stalled = drawer->state_machine.have_last_sample &&
                   (abs(delta) <= DRAWER_HOMING_STALL_TOLERANCE);

    drawer->state_machine.last_count = count;
    drawer->state_machine.have_last_sample = true;

    return spun_up && stalled;
}

DrawerStatus Drawer_Statemachine(Drawer drawer) {
    DrawerStatus retval = DRAWER_STATUS_ERROR;
    if (!drawer) {
        return retval;
    }

    GpioState button_state;
    switch (drawer->state_machine.state) {
        case DRAWER_STATE_IDLE:
            // Drawer is idle, waiting for command
            retval = DRAWER_STATUS_IDLE;
            break;

        case DRAWER_STATE_ARMING:
            // Motor is at neutral; wait for the motor controller to arm
            // (arming timer is started in Drawer_Init())
            if (mHalTimer_TimerObjElapsed(&drawer->state_machine.timer, DRAWER_ARMING_TIME_US)) {
                drawer->state_machine.state = DRAWER_STATE_HOMING_CCW;
            }
            retval = DRAWER_STATUS_HOMING;
            break;

        case DRAWER_STATE_HOMING_CCW:
#ifdef DRAWER_DEBUG
            sprintf(msg, "Homing started\r\n");
            mHalUart_SendData(drawer->debug_uart, (uint8_t*)msg, strlen(msg));
#endif // DRAWER_DEBUG
            drawer->state_machine.homed = false;
            Drawer_StartMotion(drawer, MOTOR_GOBILDA_5203_DIRECTION_CCW, DRAWER_STATE_HOMING_RUNNING);
            retval = DRAWER_STATUS_HOMING;
            break;

        case DRAWER_STATE_HOMING_CW:
            Drawer_StartMotion(drawer, MOTOR_GOBILDA_5203_DIRECTION_CW, DRAWER_STATE_HOMING_RUNNING);
            retval = DRAWER_STATUS_HOMING;
            break;

        case DRAWER_STATE_HOMING_RUNNING:
            retval = DRAWER_STATUS_HOMING;

            // Give up if this leg never reaches an end stop (e.g. encoder or coupling failure)
            if (mHalTimer_TimerObjElapsed(&drawer->state_machine.leg_timer, DRAWER_HOMING_TIMEOUT_US)) {
                Drawer_EnterError(drawer,
                    (drawer->state_machine.direction == MOTOR_GOBILDA_5203_DIRECTION_CW)
                        ? "homing timeout (CW)" : "homing timeout (CCW)");
                break;
            }
            if (Drawer_GetMotorEncoderCount(drawer) != DRAWER_STATUS_OK) {
                Drawer_EnterError(drawer, "encoder read failed while homing");
                break;
            }
            if (!Drawer_IsStalled(drawer)) {
                break;  // still moving (or still getting started)
            }

            // Reached the end stop for this leg
            MotorGobilda5203_Stop(drawer->motor);
            if (drawer->state_machine.direction == MOTOR_GOBILDA_5203_DIRECTION_CCW) {
                drawer->state_machine.open_count = drawer->state_machine.encoder_count;
                drawer->state_machine.state = DRAWER_STATE_HOMING_CW;
                drawer->shelf_status = DRAWER_SHELF_STATUS_OPEN;
#ifdef DRAWER_DEBUG
                sprintf(msg, "Homing Open DONE (%lu)\r\n", drawer->state_machine.open_count);
                mHalUart_SendData(drawer->debug_uart, (uint8_t*)msg, strlen(msg));
#endif // DRAWER_DEBUG
                break;
            }

            drawer->state_machine.close_count = drawer->state_machine.encoder_count;
#ifdef DRAWER_DEBUG
            sprintf(msg, "Homing Close DONE (%lu)\r\n", drawer->state_machine.close_count);
            mHalUart_SendData(drawer->debug_uart, (uint8_t*)msg, strlen(msg));
#endif // DRAWER_DEBUG
            // Opening decreases the count, so closed must be well above open,
            // leaving room for the stop margin at both ends
            if (drawer->state_machine.close_count <=
                drawer->state_machine.open_count + (2 * DRAWER_RUN_STOP_MARGIN_CNT)) {
                Drawer_EnterError(drawer, "homing travel too short");
                break;
            }
            drawer->state_machine.homed = true;
            drawer->shelf_status = DRAWER_SHELF_STATUS_CLOSED;
            drawer->state_machine.state = DRAWER_STATE_DONE;
            break;

        case DRAWER_STATE_BUTTON_CHECK:
            // Check button state for opening or closing the portal
            // Start the debounce timer on the first pass after the button interrupt
            if (!drawer->state_machine.debounce_started) {
                mHalTimer_StartTimerObj(&drawer->state_machine.debounce_timer);
                drawer->state_machine.debounce_started = true;
            }
            mHalGpio_Read(drawer->button, &button_state);
            if (button_state != GPIO_STATE_HIGH) {
                // Released or bounced low before the debounce time: not a real press
                drawer->state_machine.debounce_started = false;
                drawer->state_machine.state = DRAWER_STATE_IDLE;
            } else if (mHalTimer_TimerObjElapsed(&drawer->state_machine.debounce_timer,
                                                 DRAWER_BUTTON_DEBOUNCE_US)) {
                // Held high continuously for the debounce time: accept the press
                drawer->state_machine.debounce_started = false;
                if (!drawer->state_machine.homed) {
                    // Should not happen (IDLE implies homed), but never move without valid targets
                    drawer->state_machine.state = DRAWER_STATE_IDLE;
                } else if (drawer->shelf_status == DRAWER_SHELF_STATUS_CLOSED) {
                    drawer->state_machine.state = DRAWER_STATE_OPEN;
#ifdef DRAWER_DEBUG
                    sprintf(msg, "Open commanded\r\n");
                    mHalUart_SendData(drawer->debug_uart, (uint8_t*)msg, strlen(msg) + 2);
#endif // DRAWER_DEBUG
                } else {
                    drawer->state_machine.state = DRAWER_STATE_CLOSE;
#ifdef DRAWER_DEBUG
                    sprintf(msg, "Close commanded\r\n");
                    mHalUart_SendData(drawer->debug_uart, (uint8_t*)msg, strlen(msg) + 2);
#endif // DRAWER_DEBUG
                }
            }
            retval = DRAWER_STATUS_IDLE; // No action taken, still idle
            break;

        case DRAWER_STATE_OPEN:
            // Opening decreases the count; stop short of the open hard stop
            drawer->state_machine.target_count = drawer->state_machine.open_count + DRAWER_RUN_STOP_MARGIN_CNT;
            drawer->shelf_status = DRAWER_SHELF_STATUS_OPENING;
            Drawer_StartMotion(drawer, MOTOR_GOBILDA_5203_DIRECTION_CCW, DRAWER_STATE_RUNNING);
            retval = DRAWER_STATUS_BUSY;
            break;

        case DRAWER_STATE_CLOSE:
            // Closing increases the count; stop short of the closed hard stop
            drawer->state_machine.target_count = drawer->state_machine.close_count - DRAWER_RUN_STOP_MARGIN_CNT;
            drawer->shelf_status = DRAWER_SHELF_STATUS_CLOSING;
            Drawer_StartMotion(drawer, MOTOR_GOBILDA_5203_DIRECTION_CW, DRAWER_STATE_RUNNING);
            retval = DRAWER_STATUS_BUSY;
            break;

        case DRAWER_STATE_RUNNING:
            // Drawer is opening or closing
            retval = DRAWER_STATUS_BUSY;

            if (Drawer_GetMotorEncoderCount(drawer) != DRAWER_STATUS_OK) {
                Drawer_EnterError(drawer, "encoder read failed while running");
                break;
            }
            if ((drawer->state_machine.direction == MOTOR_GOBILDA_5203_DIRECTION_CW) &&
                (drawer->state_machine.encoder_count >= drawer->state_machine.target_count)) {
                MotorGobilda5203_Stop(drawer->motor);
                drawer->state_machine.state = DRAWER_STATE_DONE;
                drawer->shelf_status = DRAWER_SHELF_STATUS_CLOSED;
#ifdef DRAWER_DEBUG
                sprintf(msg, "Close DONE (%lu)\r\n", drawer->state_machine.encoder_count);
                mHalUart_SendData(drawer->debug_uart, (uint8_t*)msg, strlen(msg) + 2);
#endif // DRAWER_DEBUG
                break;
            }
            if ((drawer->state_machine.direction == MOTOR_GOBILDA_5203_DIRECTION_CCW) &&
                (drawer->state_machine.encoder_count <= drawer->state_machine.target_count)) {
                MotorGobilda5203_Stop(drawer->motor);
                drawer->state_machine.state = DRAWER_STATE_DONE;
                drawer->shelf_status = DRAWER_SHELF_STATUS_OPEN;
#ifdef DRAWER_DEBUG
                sprintf(msg, "Open DONE (%lu)\r\n", drawer->state_machine.encoder_count);
                mHalUart_SendData(drawer->debug_uart, (uint8_t*)msg, strlen(msg) + 2);
#endif // DRAWER_DEBUG
                break;
            }

            // Not at the target yet: watch for an obstruction or a run that never finishes
            if (mHalTimer_TimerObjElapsed(&drawer->state_machine.leg_timer, DRAWER_RUN_TIMEOUT_US)) {
                Drawer_EnterError(drawer, "open/close timeout");
                break;
            }
            if (Drawer_IsStalled(drawer)) {
                Drawer_EnterError(drawer, "stalled before reaching target");
                break;
            }
            break;

        case DRAWER_STATE_DONE:
            drawer->state_machine.state = DRAWER_STATE_IDLE;
            retval = DRAWER_STATUS_DONE;
            break;

        case DRAWER_STATE_ERROR:
            // Latched: motor stopped, targets invalid. Only Drawer_CmdHome() leaves
            // this state; the button is ignored (button ISR only acts in IDLE).
            retval = DRAWER_STATUS_ERROR;
            break;

        default:
            Drawer_EnterError(drawer, "unknown state");
            retval = DRAWER_STATUS_ERROR;
            break;
    }

    return retval;
}

DrawerStatus Drawer_CmdHome(Drawer drawer) {
    if (!drawer) {
        return DRAWER_STATUS_ERROR;
    }

    // Home only from rest: idle, or to recover from a latched error.
    // Anything else (arming, homing, opening, closing) is busy.
    if ((drawer->state_machine.state != DRAWER_STATE_IDLE) &&
        (drawer->state_machine.state != DRAWER_STATE_ERROR)) {
        return DRAWER_STATUS_BUSY;
    }

    // Start homing (stall-detection state is reset when each leg starts)
    drawer->state_machine.state = DRAWER_STATE_HOMING_CCW;

    return DRAWER_STATUS_OK;
}

DrawerStatus Drawer_CmdOpen(Drawer drawer) {
    if (!drawer) {
        return DRAWER_STATUS_ERROR;
    }

    if (!drawer->state_machine.homed) {
        return DRAWER_STATUS_ERROR;  // positions unknown; home first
    }
    if (drawer->state_machine.state == DRAWER_STATE_IDLE) {
        drawer->state_machine.state = DRAWER_STATE_OPEN;
        return DRAWER_STATUS_OK;
    }
    return DRAWER_STATUS_BUSY;
}

DrawerStatus Drawer_CmdClose(Drawer drawer) {
    if (!drawer) {
        return DRAWER_STATUS_ERROR;
    }

    if (!drawer->state_machine.homed) {
        return DRAWER_STATUS_ERROR;  // positions unknown; home first
    }
    if (drawer->state_machine.state == DRAWER_STATE_IDLE) {
        drawer->state_machine.state = DRAWER_STATE_CLOSE;
        return DRAWER_STATUS_OK;
    }
    return DRAWER_STATUS_BUSY;
}

#ifdef DRAWER_DEBUG
Uart Drawer_GetUart(Drawer drawer) {
    if (drawer) {
        return drawer->debug_uart;
    }
    return NULL;
}
#endif // DRAWER_DEBUG
