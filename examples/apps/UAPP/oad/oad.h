#ifndef OAD_H
#define OAD_H

#include <openthread/config.h>
#include <openthread-core-config.h>
#include <openthread/tasklet.h>
#include <openthread/thread.h>
#include <openthread/coap.h>
#include <openthread/platform/logging.h>
#include <openthread/dataset.h>

#include <ti/sysbios/knl/Queue.h>

#include "oad_storage.h"
#include "uapp.h"


#define DEFAULT_COAP_HEADER_TOKEN_LEN 2

#ifndef OAD_BLOCK_SIZE
#define OAD_BLOCK_SIZE 512
#endif

#define NV_OAD_ID    0x0001

#define IMG_URI "oad/img"   // Distributor Exposed
#define REG_URI "oad/reg"   // Distributor Exposed
#define NTF_URI "oad/ntf"   // Target Exposed
#define FWV_URI "oad/fwv"   // Target Exposed

#define NVS_NTF_REQ     0
#define NVS_ADDR_INFO   1
#define NVS_LAST_BLOCK  2
#define NVS_BLOCK_COUNT 3
#define NVS_PAUSE       4

typedef enum
{
    Downloading, 
    Aborted,
    Paused,
    Waiting
} oadStatus_e;

typedef enum
{
    NotifyReq,
    FirmwareReq,
    ImageBlockReq,
    DownloadResume,
    DownloadComplete
} oadEvent_e;

typedef struct __attribute__((packed))
{
    otIp6Address address;
    uint16_t     port;
} addressInfo_t;

typedef struct __attribute__((packed))
{
    uint8_t         imageID;
    uint32_t        totalBlocks;
    uint32_t        currentBlock;
    addressInfo_t   distributorInfo;
} downloadInfo_t;

/* OAD Queue Elements */
typedef struct
{
    Queue_Elem      element;
    oadEvent_e      event;
    uint16_t        length;
    uint8_t*        message;
    otMessage*      responseMessage;
    addressInfo_t   messageInfo;
} targetQElement_t;

// Packets Types
typedef struct __attribute__((packed))
{
    otIp6Address    ipAddress;
    char            version[16];
    uint8_t         imageID[8];
    uint8_t         platformType;
} regMessage_t;

typedef struct __attribute__((packed))
{
    uint8_t     imageID;
    uint32_t    blockNumber;
    uint16_t    blockCount;
} imgBlockRequest_t;

typedef struct __attribute__((packed))
{
    uint8_t     imageID;
    uint16_t    blockNumber;
    uint8_t     data[OAD_BLOCK_SIZE];
} imgBlockResponse_t;

typedef struct __attribute__((packed))
{
    uint8_t             imageID;
    oadImagePayload_t   imageHeader;
} notifyRequest_t;

typedef struct __attribute__((packed))
{
    uint8_t imageID;
    uint8_t status;
} notifyResponse_t;

/**
 * @fn OAD_open
 *
 * @brief  Initializes the OAD module on network connection event.
 *
 * @return None
 */
void OAD_open(void);

/**
 * @fn OAD_close
 *
 * @brief  Close the OAD module.
 *
 * @return None
 */
void OAD_close(void);

/**
 * @fn OAD_abort
 *
 * @brief  Abort firmware download on transmission error.
 *
 * @return None
 */
void OAD_abort(void);

/**
 * @fn OAD_pause
 *
 * @brief  Pause OAD module, if valid download in progress.
 *
 * @return None
 */
void OAD_pause(void);

/**
 * @fn OAD_resume
 *
 * @brief  Download resume on service recovery or reboot.
 *
 * @return None
 */
void OAD_resume(void);

/**
 * @fn OAD_processQueue
 *
 * @brief  Processes the oadEvent_e queued
 *
 * @return None
 */
void OAD_processQueue(void);

/**
 * @fn OAD_processCtrlEvents
 *
 * @brief Processes the periodic control events (like the registration)
 *
 * @param event The event received
 *
 * @return None
 */
void OAD_processCtrlEvents(appEvent_e event);

/**
 * @fn OAD_infoSet
 *
 * @brief Set data to OAD NVS
 *
 * @param p         Pointer to the NV data
 * @param length    Size of the data
 * @param index     sub_id of OAD NVS
 *
 * @return status (write success/failure)
 */
uint8_t OAD_infoSet(void* p, uint16_t length, uint8_t index);

/**
 * @fn OAD_infoGet
 *
 * @brief Get data from OAD NVS
 *
 * @param p         Pointer to the NV data
 * @param length    Size of the data
 * @param index     sub_id of OAD NVS
 *
 * @return status (read success/failure)
 */
uint8_t OAD_infoGet(void* p, uint16_t length, uint8_t index);

/**
 * @fn enqueMessage
 *
 * @brief Creates a targetQElement_t with the specified params and enqueue it on the OAD event queue.
 *
 * @param event             The oad event type.
 * @param context           The connection Handle this request is from.
 * @param message           Pointer to the CoAP message.
 * @param messageInfo       Source/Destination Address and Port.
 * @param responseMessage   Pointer to the responseMessage, NULL if unsolicited.
 *
 * @return status indicating the success/fail of the operation.
 */
uint8_t enqueMessage(oadEvent_e event, void *context, otMessage *message, const otMessageInfo *messageInfo, otMessage *responseMessage);

/**
 * @fn sendResponse
 *
 * @brief Send a CoAP response message
 *
 * @param element   Pointer to receive data.
 * @param data      Pointer to response message.
 * @param length    Size of data
 *
 * @return None
 */
void sendResponse(targetQElement_t *element, uint8_t *data, uint16_t length);

/**
 * @fn sendRequest
 *
 * @brief Send a CoAP request message
 *
 * @param element   Pointer to message info.
 * @param type      Type of message {POST, PUT, GET, DEL}
 * @param code      Return code of the CoAP message
 * @param uri       CoAP resource path name
 * @param handler   Callback function fot the message.
 *
 * @return None
 */
void sendRequest(targetQElement_t *element, otCoapType type, otCoapCode code, const char* uri, otCoapResponseHandler handler);

#endif // OAD_H
