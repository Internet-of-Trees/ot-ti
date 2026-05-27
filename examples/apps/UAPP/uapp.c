// Includes
#include "uapp.h"

#include <openthread/config.h>
#include <openthread-core-config.h>
#include <openthread/coap.h>
#include <openthread/dataset.h>
#include <openthread/tasklet.h>
#include <openthread/thread.h>
#include "openthread/error.h"
#include "otsupport/otrtosapi.h"
#include "otsupport/otinstance.h"
#include "otstack.h"
//#include "oad_image_header.h"

#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include <sched.h>
#include <pthread.h>
#include <mqueue.h>

#include <utils/uart.h>
#include <ti/drivers/GPIO.h>
#include <ti/drivers/apps/Button.h>
#include <ti/drivers/apps/LED.h>
#include "ti_drivers_config.h"

#include "task_config.h"
#include "utils/debug.h"
#include "utils/code_utils.h"

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

// Defines
#ifndef SOFTWARE_VER
#define SOFTWARE_VER { '0', '0', '0', '1' } 
#endif
#define OAD_PROC_QUEUE_MAX_MSG (11)

static void processEvent(appEvent_e event);
static void GPIO_Init(void);
static void processOtStackEvents(uint8_t event, void *aContext);
static otError setupCoapServer(otInstance *instance);

struct OAD_ProcQueueMsg {
    appEvent_e event;
};

QueueHandle_t OAD_procQueueHandle = NULL;

const  char  OAD_procQueueName[] = "/oad_process";
static mqd_t OAD_procQueueDesc;

uint8_t networkSetup = 0;
const otIp6Address *address;


#define OAD_TASK_STACK_SIZE     2048 // In "word", quindi 2048 * 4 bytes = 8KB
#define OAD_TASK_PRIORITY       2    // Priorità media (più alta di 1, più bassa dello stack radio)
// Functions
/**
 * @fn OAD_taskCreate
 *
 * @brief This function creates a thread for the OAD_task
 *
 * @return None
 */
void OAD_taskCreate(void)
{
    TaskHandle_t xHandle = NULL;

    // Creiamo il task
    BaseType_t xReturned = xTaskCreate(
        OAD_task,               /* Funzione che implementa il task */
        "OAD Task",             /* Nome testuale per il debug */
        OAD_TASK_STACK_SIZE,    /* Dimensione dello stack in WORDS */
        NULL,                   /* Parametri passati al task (pvParameters) */
        OAD_TASK_PRIORITY,      /* Priorità del task */
        &xHandle                /* Handle del task (opzionale) */
    );

    if (xReturned != pdPASS)
    {
        // Se arrivi qui, probabilmente hai finito la memoria HEAP
        logMessage("ERROR: Failed to create OAD Task");
    }
    else
    {
        logMessage("OAD Task created successfully");
    }
}


void OAD_task (void *pvParameters)
{
    uartClear();
    logMessage("Initializing OAD Task");

    OAD_procQueueHandle = xQueueCreate(OAD_PROC_QUEUE_MAX_MSG, sizeof(struct OAD_ProcQueueMsg));
    if (OAD_procQueueHandle == NULL) {
        logMessage("Error: Could not create OAD processing queue");
        vTaskDelete(NULL); // Se fallisce, eliminiamo il task
    }
    
    logMessage("Processing queue initialized");

    OtStack_taskCreate();
    OtStack_registerCallback(processOtStackEvents);
    
    // Setup Thread Interface
    if (OtStack_setupInterfaceAndNetwork() == false)
    {
        logMessage("Can't setup Thread Interface");
    }
    else
    {
        logMessage("Thread Interface Up");
    }

    uint8_t version[4] = SOFTWARE_VER;
    logMessage("OAD Task - Client v.%c.%c.%c.%c", version[0], version[1], version[2], version[3]);

    while (1)
    {
        struct OAD_ProcQueueMsg message;
        
        // Sostituisce mq_receive.
        if (xQueueReceive(OAD_procQueueHandle, &message, portMAX_DELAY) == pdPASS)
        {
            processEvent(message.event);
        }
        else 
        {
            logMessage("Error receiving message from queue");
        }
    }


}

/**
 * @fn processOtStackEvents
 *
 * @brief Processes the OT stack events
 */
static void processOtStackEvents(uint8_t event, void *aContext)
{
    (void) aContext;
    switch (event)
    {
        case OT_STACK_EVENT_NWK_JOINED:
        {
            app_postEvt(NetworkJoined);
            break;
        }
        case OT_STACK_EVENT_NWK_JOINED_FAILURE:
        {
            app_postEvt(NetworkJoinFailed);
            break;
        }
        case OT_STACK_EVENT_NWK_DATA_CHANGED:
        {
            app_postEvt(NetworkSetup);
            break;
        }
        case OT_STACK_EVENT_DEV_ROLE_CHANGED:
        {
            app_postEvt(DeviceRoleChanged);
            break;
        }
        default: break;
    }
}

/**
 * @fn processEvent
 *
 * @brief Processes an Application Event
 */
static void processEvent(appEvent_e event)
{
    switch(event)
    {
        case NetworkSetup:
        {
            // Setup CoAP server only once
            if (networkSetup == 0)
            {
                setupCoapServer(OtInstance_get());
                // OAD_open(); // DISABILITATO
                address = otThreadGetMeshLocalEid(OtInstance_get());
                networkSetup = 1;
            }
            break;
        }
        case NetworkJoined:
        {
            logMessage("Joined Network");
            (void)OtStack_setupNetwork();
            break;
        }
        case NetworkJoinFailed:
        {
            logMessage("Can't join on Network");
            break;
        }
        case DeviceRoleChanged:
        {
            OtRtosApi_lock();
            otDeviceRole role = otThreadGetDeviceRole(OtInstance_get());
            OtRtosApi_unlock();
            switch (role)
            {
                case OT_DEVICE_ROLE_DISABLED:
                {
                    logMessage("Device disabled");
                    GPIO_write(CONFIG_GPIO_GLED, CONFIG_GPIO_LED_OFF);
                    GPIO_write(CONFIG_GPIO_RLED, CONFIG_GPIO_LED_OFF);
                    break;
                }
                case OT_DEVICE_ROLE_DETACHED:
                {
                    logMessage("Device detached");
                    GPIO_write(CONFIG_GPIO_GLED, CONFIG_GPIO_LED_OFF);
                    GPIO_write(CONFIG_GPIO_RLED, CONFIG_GPIO_LED_ON);
                    // OAD_pause(); // DISABILITATO
                    break;
                }
                case OT_DEVICE_ROLE_CHILD:
                case OT_DEVICE_ROLE_ROUTER:
                case OT_DEVICE_ROLE_LEADER:
                {
                    logMessage("Device role changed: %s", (role == OT_DEVICE_ROLE_CHILD)? "child": (role == OT_DEVICE_ROLE_ROUTER)? "router" : "leader");
                    GPIO_write(CONFIG_GPIO_GLED, CONFIG_GPIO_LED_ON);
                    GPIO_write(CONFIG_GPIO_RLED, CONFIG_GPIO_LED_OFF);
                    // OAD_resume(); // DISABILITATO
                    break;
                } 
            }
            break;
        }
#if 0 // DISABILITATO: Eventi del vecchio OAD
        case OADRegister:
        {
            OAD_processCtrlEvents(event);
            break;
        }
        case OADQueue:
        {
            OAD_processQueue();
            break;
        }
#endif
        default: break;
    }
}

/**
 * @fn GPIO_Init
 *
 * @brief Initialize Board's LEDS
 */
static void GPIO_Init(void)
{
    /* Setup green LED */
    GPIO_setConfig(CONFIG_GPIO_GLED, GPIO_CFG_OUT_STD | GPIO_CFG_OUT_LOW);
    GPIO_write(CONFIG_GPIO_GLED, CONFIG_GPIO_LED_OFF);

    /* Setup red LED */
    GPIO_setConfig(CONFIG_GPIO_RLED, GPIO_CFG_OUT_STD | GPIO_CFG_OUT_LOW);
    GPIO_write(CONFIG_GPIO_RLED, CONFIG_GPIO_LED_OFF);
}

// Docs in uapp.h
void app_postEvt(appEvent_e event)
{
    struct OAD_ProcQueueMsg message;
    int ret;
    message.event = event;
    ret = mq_send(OAD_procQueueDesc, (const char *)&message, sizeof(message), 0);
    if (ret != 0)
    {
        logMessage("Error on mq_send for app_postEvt");
    }
    (void)ret;
}

/**
 * @fn setupCoapServer
 *
 * @brief Start the OT CoapServer on default port
 */
static otError setupCoapServer(otInstance *instance)
{
    otError error = OT_ERROR_NONE;

    OtRtosApi_lock();
    error = otCoapStart(instance, OT_DEFAULT_COAP_PORT);
    OtRtosApi_unlock();
    otEXPECT(error == OT_ERROR_NONE);
    // We can expose more CoAP resources here if needed

exit:
    if (error != OT_ERROR_NONE)
    {
        logMessage("Error setting up CoapServer: %s", otThreadErrorToString(error));
    }
    return error;
}
