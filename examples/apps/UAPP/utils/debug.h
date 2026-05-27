#ifndef DEBUG_H
#define DEBUG_H

#include <stdarg.h>
#include <openthread/thread.h>

#define FORMAT_COAP_CODE(code) ((((code >> 5) & 0x7) * 100) + (code & 0x1f))

void initUARTDebug();
void uartClear();

/**
 * @fn logMessage
 *
 * @brief Prints a message to the UART interface.
 *
 * The message is formatted according to the standard printf-style format string.
 *
 * @param fmt   The format string that specifies how subsequent arguments are converted 
 *              for output, as in printf.
 * 
 * @param ...   Additional arguments to be formatted according to fmt.
 *
 * @return None
 */
void logMessage(const char *fmt, ...);

/**
 * @fn infoIp6Address
 *
 * @brief Prints an info message with an Ip6Address to the UART interface.
 *
 *
 * @param fmt       The message to print before the address.
 *
 * @param address   The address to print.
 * 
 * @return None
 */
void infoIp6Address(const char *fmt, const otIp6Address address);

#endif // DEBUG_H
