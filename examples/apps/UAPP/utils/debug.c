// INCLUDES

#include "debug.h"

#include <stdio.h>
#include <stdarg.h>
#include <stdint.h>
#include <string.h>
#include <utils/uart.h>
#include <ti/display/Display.h>
#include "ti_drivers_config.h"

#include "openthread-core-config.h"
#include <openthread/logging.h>
#include <openthread/platform/logging.h>

// Local Variables

static Display_Handle serialHandle;

void initUARTDebug()
{
    /* Initialize the UART terminal*/
    Display_Params params;
    Display_Params_init(&params);
    params.lineClearMode = DISPLAY_CLEAR_BOTH;
    serialHandle = Display_open(Display_Type_UART, &params);
}

void uartClear()
{
    Display_printf(serialHandle, 0, 0, "\033[2J\033[0;0H");
}

void logMessage(const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    Display_vprintf(serialHandle, 0, 0, fmt, args);
    va_end(args);
}

void infoIp6Address(const char *fmt, const otIp6Address address)
{
    Display_printf(serialHandle, 0, 0, "%s %02x%02x", fmt, address.mFields.m8[14], address.mFields.m8[15]);
}

// Platform Uart OT Interaction -> unused

/**
 * Documented in openthread/platform/uart.h.
 */
void otPlatUartReceived(const uint8_t *aBuf, uint16_t aBufLength)
{
    (void)aBuf;
    (void)aBufLength;
    /* Do nothing. */
}

/**
 * Documented in openthread/platform/uart.h.
 */
void otPlatUartSendDone(void)
{
    /* Do nothing. */
}

void otPlatLog(otLogLevel aLogLevel, otLogRegion aLogRegion, const char *aFormat, ...)
{
    (void)aLogLevel;
    (void)aLogRegion;
}
