// #include <openthread/config.h>
// #include <openthread-core-config.h>
// #include <openthread/coap.h>
// #include <openthread/dataset.h>
// #include <openthread/tasklet.h>
// #include <openthread/thread.h>
// #include "oad_image_header.h"
// #include "openthread/error.h"
// #include "otsupport/otrtosapi.h"
// #include "otsupport/otinstance.h"
// #include "otstack.h"
//
// #include <stddef.h>
// #include <string.h>
// #include <stdio.h>
// #include <sched.h>
// #include <pthread.h>
// #include <mqueue.h>
//
// #include <utils/uart.h>
// #include <ti/drivers/GPIO.h>
// #include <ti/drivers/apps/Button.h>
// #include <ti/drivers/apps/LED.h>
// #include "ti_drivers_config.h"
//
// #include "task_config.h"
// #include "utils/debug.h"
// #include "utils/code_utils.h"
//
//
//
#include <FreeRTOS.h>
#include <task.h>

#include <stdio.h>
#include <string.h>
#include <assert.h>

#include "task_config.h"
#include <openthread-core-config.h>
#include <openthread/config.h>

#include <openthread/diag.h>
#include <openthread/tasklet.h>
#include <openthread/platform/misc.h>

#include "openthread-system.h"
#include "common/code_utils.hpp"

#include "lib/platform/reset_util.h"
#include <openthread/dataset_ftd.h>
#include <openthread/dataset.h>
#include <openthread/thread_ftd.h>






void *otPlatCAlloc(size_t aNum, size_t aSize)
{
    return calloc(aNum, aSize);
}

// OpenThread chiama questa funzione per liberare la memoria
void otPlatFree(void *aPtr)
{
    free(aPtr);
}

void setNetworkConfiguration(otInstance *aInstance)
{
    otError           error;
    static char          aNetworkName[] = "OpenThreadDemo";
    otOperationalDataset aDataset;

    memset(&aDataset, 0, sizeof(otOperationalDataset));

    /*
     * Fields that can be configured in otOperationDataset to override defaults:
     *     Network Name, Mesh Local Prefix, Extended PAN ID, PAN ID, Delay Timer,
     *     Channel, Channel Mask Page 0, Network Key, PSKc, Security Policy
     */
    aDataset.mActiveTimestamp.mSeconds             = 1;
    aDataset.mActiveTimestamp.mTicks               = 0;
    aDataset.mActiveTimestamp.mAuthoritative       = false;
    aDataset.mComponents.mIsActiveTimestampPresent = true;

    /* Set Channel to 15 */
    aDataset.mChannel                      = 14;
    aDataset.mComponents.mIsChannelPresent = true;

    /* Set Pan ID to 2222 */
    aDataset.mPanId                      = (otPanId)0x1234;
    aDataset.mComponents.mIsPanIdPresent = true;

    /* Set Extended Pan ID to 1111111122222222 */
    uint8_t extPanId[OT_EXT_PAN_ID_SIZE] = {0x11, 0x11, 0x11, 0x11, 0x22, 0x22, 0x22, 0x22};
    memcpy(aDataset.mExtendedPanId.m8, extPanId, sizeof(aDataset.mExtendedPanId));
    aDataset.mComponents.mIsExtendedPanIdPresent = true;

    /* Set network key to 00112233445566778899AABBCCDDEEFF */
    uint8_t key[OT_NETWORK_KEY_SIZE] = {0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF};
    memcpy(aDataset.mNetworkKey.m8, key, sizeof(aDataset.mNetworkKey));
    aDataset.mComponents.mIsNetworkKeyPresent = true;

    /* Set Network Name to OTCodelab */
    size_t length = strlen(aNetworkName);
    assert(length <= OT_NETWORK_NAME_MAX_SIZE);
    memcpy(aDataset.mNetworkName.m8, aNetworkName, length);
    aDataset.mComponents.mIsNetworkNamePresent = true;

    error = otDatasetGeneratePskc("TMPSENS1", &aDataset.mNetworkName, &aDataset.mExtendedPanId, &aDataset.mPskc);
    


    otDatasetSetActive(aInstance, &aDataset);
    /* Set the router selection jitter to override the 2 minute default.
       CLI cmd > routerselectionjitter 20
       Warning: For demo purposes only - not to be used in a real product */
    uint8_t jitterValue = 20;
    otThreadSetRouterSelectionJitter(aInstance, jitterValue);
}

void setupNetwork(otInstance *instance) {

    setNetworkConfiguration(instance); 
    otIp6SetEnabled(instance, true);
    otThreadSetEnabled(instance, true);


}

int app_main(int argc, char *argv[]) 
{

    otInstance *instance;
    OT_SETUP_RESET_JUMP(argv);
pseudo_reset:
    otSysInit(argc, argv);
    
    instance = otInstanceInitSingle();
    
    assert(instance);


    while (!otSysPseudoResetWasRequested())
    {
        otTaskletsProcess(instance);
        otSysProcessDrivers(instance);

        vTaskDelay(pdMS_TO_TICKS(5000)); 
 

    }

    otInstanceFinalize(instance);
//     UART2_Handle uart;
//     UART2_Params uartParams;
//
//     // Inizializza i parametri standard (115200 baud, 8N1)
//     UART2_Params_init(&uartParams);
//     uartParams.baudRate = 115200;
//
//     // Apre la UART (Usa 0, o CONFIG_UART2_0 se hai l'include di sysconfig)
//     uart = UART2_open(0, &uartParams);
//
//     if (uart == NULL) {
//         while(1); // Se fallisce, fermati qui (puoi debuggare qui)
//     }
//
//     const char *msg1 = "\r\n========================\r\n";
//     const char *msg2 = " APP FLASHATA CON SUCCESSO! \r\n";
// const char *msg3 = "========================\r\n";
//     size_t written;
//
//     // Stampa il benvenuto
//     UART2_write(uart, msg1, strlen(msg1), &written);
//     UART2_write(uart, msg2, strlen(msg2), &written);
//     UART2_write(uart, msg3, strlen(msg3), &written);
//
//     int counter = 0;
//     char buffer[64];
//
//     while (1) 
//     {
//         // Formatta una stringa e la invia ogni 5 secondi
//         sprintf(buffer, "[%d] App is running...\r\n", counter++);
//         UART2_write(uart, buffer, strlen(buffer), &written);
//
//         vTaskDelay(pdMS_TO_TICKS(5000)); 
//     } 
}
