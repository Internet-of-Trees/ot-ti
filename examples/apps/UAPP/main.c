/******************************************************************************

 @file main.c

 @brief main entry of the example application

 Group: CMCU, LPC
 Target Device: cc13xx_cc26xx

 ******************************************************************************
 
 Copyright (c) 2017-2023, Texas Instruments Incorporated
 All rights reserved.

 Redistribution and use in source and binary forms, with or without
 modification, are permitted provided that the following conditions
 are met:

 *  Redistributions of source code must retain the above copyright
    notice, this list of conditions and the following disclaimer.

 *  Redistributions in binary form must reproduce the above copyright
    notice, this list of conditions and the following disclaimer in the
    documentation and/or other materials provided with the distribution.

 *  Neither the name of Texas Instruments Incorporated nor the names of
    its contributors may be used to endorse or promote products derived
    from this software without specific prior written permission.

 THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR
 CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

 ******************************************************************************
 
 
 *****************************************************************************/

/******************************************************************************
 Includes
 *****************************************************************************/

/* Standard Library Header files */
#include <FreeRTOS.h>

#include <assert.h>
#include <stdint.h>

/* Driver Header files */
#include <ti/display/Display.h>
#include <ti/drivers/GPIO.h>
#include <ti/drivers/NVS.h>

#include <ti/drivers/AESECB.h>
#include <ti/drivers/SHA2.h>
#include <ti/drivers/ECJPAKE.h>

/* Example/Board Header files */
#include "ti_drivers_config.h"
#include <task.h>

#define DEBUG_STACK_SIZE 1024
StackType_t debugStack[DEBUG_STACK_SIZE];
StaticTask_t debugTaskBuffer;
/******************************************************************************
 Public Functions
 *****************************************************************************/

/**
 * Entry point for the application.
 *
 * Creates the OpenThread Stack task and Application task, then starts the
 * TI-RTOS scheduler.
 *
 * @note This function should never return.
 */
extern uint32_t _intvecs_base_address;
extern void OAD_taskCreate(void);

void otPlatUartReceived(const uint8_t *aBuf, uint16_t aBufLength) {
    (void)aBuf; (void)aBufLength; // Non fa nulla
}

void otPlatUartSendDone(void) {
    // Non fa nulla
}


int main(void)
{
    /* Call driver init functions */

    HWREG(NVIC_VTABLE) = (uint32_t)&_intvecs_base_address;
    //Board_initGeneral();
    //
    __asm volatile("cpsie i");
    Board_init();

    // TODO: Check utility
#if (BOARD_DISPLAY_USE_UART || BOARD_DISPLAY_USE_LCD)
    Display_init();
#endif

    GPIO_init();

    NVS_init();

    ECJPAKE_init();

    AESECB_init();

    SHA2_init();

    OAD_taskCreate();
    
    vTaskStartScheduler();

    return (0);
}

