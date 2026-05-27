// Includes
#include "oad.h"

#include <openthread/config.h>
#include <openthread-core-config.h>
#include <openthread/tasklet.h>
#include <openthread/thread.h>
#include <openthread/coap.h>
#include <openthread/platform/logging.h>
#include <openthread/dataset.h>
#include "openthread/error.h"
#include "openthread/message.h"
#include "otsupport/otrtosapi.h"
#include "otsupport/otinstance.h"
#include "platform/nv/nvintf.h"
#include "platform/nv/nvocmp.h"

#include <stddef.h>
#include <string.h>
#include <sched.h>
#include <pthread.h>

#include "ti_drivers_config.h"
#include <ti/drivers/dpl/EventP.h>
//#include <ti/sysbios/BIOS.h>
#include <ti/devices/DeviceFamily.h>
#include DeviceFamily_constructPath(driverlib/sys_ctrl.h)
#include DeviceFamily_constructPath(driverlib/chipinfo.h)
//#include <ti/sysbios/knl/Queue.h>
#include <ti/drivers/dpl/Queue.h>
#include "uapp.h"
#include "utils/debug.h"
#include "utils/code_utils.h"
#include "oad_image_header.h"
#include "oad_storage.h"
#include "flash_interface.h"

// Defines
static otError setupCoapResource(otInstance *nstance, otCoapResource *oadResource);
static void handleNotify(void* context, otMessage* message, const otMessageInfo* messageInfo);
static uint32_t processNotify(targetQElement_t* element);
static void handleFirmwareVersion(void* context, otMessage* message, const otMessageInfo* messageInfo);
static void processFirmwareVersion(targetQElement_t* element);
static void sendImageBlockRequest(targetQElement_t* element);
static void blockRequestCallback(void *context, otMessage *message, const otMessageInfo *messageInfo, otError result);
static uint8_t processImageBlock(targetQElement_t* element);
static uint8_t writeImageBlock(imgBlockResponse_t* response);
static void sendRegistration(void);
static void registrationCallback(void *context, otMessage *message, const otMessageInfo *messageInfo, otError result);
static uint8_t finalizeDownload();


static otCoapResource ntfResource;
static otCoapResource fwvResource;
static Queue_Struct oadQueue;
static Queue_Handle oadQueueHandler;
static NVINTF_nvFuncts_t sNvoctpOADFps = { 0 };
static downloadInfo_t downloadInfo;

// Docs on oad.h
uint8_t OAD_infoSet(void* p, uint16_t length, uint8_t index)
{
    if (sNvoctpOADFps.writeItem == NULL || p == NULL)
    {
        return 0;
    }
    NVINTF_itemID_t id;
    id.systemID = NVINTF_SYSID_APP;
    id.itemID   = NV_OAD_ID;
    id.subID    = index;
    return !sNvoctpOADFps.writeItem(id, length, p);
}

// Docs on oad.h
uint8_t OAD_infoGet(void* p, uint16_t length, uint8_t index)
{
    if (sNvoctpOADFps.writeItem == NULL || p == NULL)
    {
        return 0;
    }
    NVINTF_itemID_t id;
    id.systemID = NVINTF_SYSID_APP;
    id.itemID   = NV_OAD_ID;
    id.subID    = index;
    return !sNvoctpOADFps.readItem(id, 0, length, p);
}

// Docs on oad.h
void OAD_open(void)
{
    logMessage("OAD Open");
    otError error;
    // Init NV settings
    NVOCMP_loadApiPtrsExt(&sNvoctpOADFps);
    Queue_construct(&oadQueue, NULL);
    oadQueueHandler = Queue_handle(&oadQueue);
    // Register Target CoAP URI
    ntfResource.mHandler = &handleNotify;
    ntfResource.mUriPath = (const char*)NTF_URI;
    ntfResource.mContext = OtInstance_get();
    error = setupCoapResource(OtInstance_get(), &ntfResource);
    if (error != OT_ERROR_NONE)
    {
        logMessage("Can't setup notify resource: %d %s", error, otThreadErrorToString(error));
    }
    else
    {
        logMessage("Notify URI Exposed");
    }
    fwvResource.mHandler = &handleFirmwareVersion;
    fwvResource.mUriPath = (const char*)FWV_URI;
    fwvResource.mContext = OtInstance_get();
    error = setupCoapResource(OtInstance_get(), &fwvResource);
    if (error != OT_ERROR_NONE)
    {
        logMessage("Can't setup notify resource: %d %s", error, otThreadErrorToString(error));
    }
    else
    {
        logMessage("Firmware Resource Exposed");
    }
    // Register to distributor
    sendRegistration();
}

// Docs on oad.h
void OAD_close(void)
{
    logMessage("OAD Close");
    // Clear NVS
    uint32_t blocks = 0;
    notifyResponse_t response;
    addressInfo_t address;
    // Used for setting variables to all 0s, so the NVS should have only 0s.
    memset(&response, 0, sizeof(notifyResponse_t));
    memset(&address, 0, sizeof(addressInfo_t));
    OAD_infoSet((void *)(&response), sizeof(notifyResponse_t), NVS_NTF_REQ);
    OAD_infoSet((void *)(&address), sizeof(addressInfo_t), NVS_ADDR_INFO);
    OAD_infoSet(&blocks, sizeof(uint32_t), NVS_LAST_BLOCK);
    OAD_infoSet(&blocks, sizeof(uint32_t), NVS_BLOCK_COUNT);
    downloadInfo.totalBlocks = 0;
    downloadInfo.currentBlock = 0;
    downloadInfo.imageID = 0;
    OADStorageClose();
}

// Docs on oad.h
void OAD_abort(void)
{
    logMessage("OAD Abort");
    OAD_close();
}

// Docs on oad.h
void OAD_pause(void)
{
    uint32_t imageBlocks = 0;
    OAD_infoGet(&imageBlocks, sizeof(uint32_t), NVS_BLOCK_COUNT);
    if (imageBlocks)
    {
        logMessage("OAD Pause");
        uint8_t paused = 1; 
        OAD_infoSet((void*)&paused, sizeof(uint8_t), NVS_PAUSE);
        // Close Storage?
        OADStorageClose();
    }
}

// Docs on oad.h
void OAD_resume(void)
{
    // Remove paused state
    uint8_t paused = 0;
    OAD_infoSet((void*)&paused, sizeof(uint8_t), NVS_PAUSE);
    // Retrieve OAD infos from NVS
    OADStorageInit();
    notifyRequest_t notifyRequest;
    OAD_infoGet((void*)&notifyRequest, sizeof(notifyRequest_t), NVS_NTF_REQ);
    downloadInfo.imageID = notifyRequest.imageID;
    OAD_infoGet((void*)&downloadInfo.distributorInfo, sizeof(addressInfo_t), NVS_ADDR_INFO);
    OAD_infoGet((void*)&downloadInfo.currentBlock, sizeof(uint32_t), NVS_LAST_BLOCK);
    OAD_infoGet((void*)&downloadInfo.totalBlocks, sizeof(uint32_t), NVS_BLOCK_COUNT);
    if (downloadInfo.totalBlocks > 0)
    {
        if (downloadInfo.currentBlock > downloadInfo.totalBlocks)
        {
            downloadInfo.totalBlocks = 0;
            return;
        }
        // Resume download
        logMessage("TODO OAD Resume: %d/%d", downloadInfo.currentBlock, downloadInfo.totalBlocks);
        targetQElement_t* element = malloc(sizeof(targetQElement_t));
        if (element != NULL)
        {
            element->messageInfo = downloadInfo.distributorInfo;
            element->event = DownloadResume;

            Queue_put(oadQueueHandler, (Queue_Elem*)element);
            app_postEvt(OADQueue);
        }
        else
        {
            logMessage("Can't alloc element on Download Resuming");
            OAD_abort();
        }
    }
}

// Docs on oad.h
void OAD_processQueue(void)
{
    logMessage("OAD Process queue");
    targetQElement_t* element = Queue_get(oadQueueHandler);
    if (element == NULL)
    {
        return;
    }
    oadEvent_e event = element->event;
    switch (event)
    {
        case NotifyReq:
        {
            if (downloadInfo.totalBlocks > 0)
            {
                // TOSEE: Try Resume?
                logMessage("Discarding Notify -> already in download");
                break;
            }
            logMessage("Notify Request: %d", event);
            uint32_t blocks = processNotify(element);
            if (blocks)
            {
                logMessage("Starting Image Download");
                sendImageBlockRequest(element);
            }
            else
            {
                logMessage("Image Notification Rejected");
                OAD_abort();
            }
            break;
        }
        case FirmwareReq:
        {
            logMessage("Firmware Request: %d", event);
            processFirmwareVersion(element);
            break;
        }
        case ImageBlockReq:
        {
            logMessage("Image Block Request: %d", event);
            processImageBlock(element);
            break;
        }
        case DownloadResume:
        {
            logMessage("Download Resume: %d", event);
            processImageBlock(element);
            break;
        }
        // Unused -> the download is finalized on last block receive
        case DownloadComplete:
        {
            logMessage("Download Complete: %d", event);
            finalizeDownload();
            break;
        }
        default:
        {
            logMessage("Invalid OAD event: %d", event);
            break;
        }
    }
    free(element);
}

// Docs on oad.h
void OAD_processCtrlEvents(appEvent_e event)
{
    // TOSEE: Implement a timer for this event?
    logMessage("OAD Process Control Event");
    if (event & OADRegister)
    {
        sendRegistration();
    }
}

// Docs on oad.h
uint8_t enqueMessage(oadEvent_e event, void *context, otMessage *message, const otMessageInfo *messageInfo, otMessage *responseMessage)
{
    uint8_t status = 1;
    uint16_t read;
    uint16_t length = otMessageGetLength(message) - otMessageGetOffset(message);
    uint16_t size = otMessageGetLength(message);
    targetQElement_t* element = malloc(sizeof(targetQElement_t) + length);
    memset(element, 0, sizeof(targetQElement_t) + length);
    otEXPECT_ACTION(element != NULL, status = 0);
    element->message = (uint8_t*)(element + 1);
    element->event = event;
    element->messageInfo.address = messageInfo->mPeerAddr;
    element->messageInfo.port = messageInfo->mPeerPort;
    element->responseMessage = responseMessage;
    element->length = length;
    read = otMessageRead(message, otMessageGetOffset(message), element->message, length);
    // logMessage("Message Size: %d, Offset: %d", otMessageGetLength(message), otMessageGetOffset(message));
    // for (uint16_t i = 0; i < size; i++)
    // {
    //    logMessage("%d) Value: %02x", i, *(((uint8_t*)message) + i));
    // }
    logMessage("Bytes read from message: %d", read);
    Queue_put(oadQueueHandler, (Queue_Elem*)element);
    app_postEvt(OADQueue);

exit:
    if (status == 0 && element)
    {
        free(element);
    }
    return status;
}

// Docs on oad.h
void sendResponse(targetQElement_t *element, uint8_t *data, uint16_t length)
{
    otError error = OT_ERROR_NONE;
    otMessageInfo messageInfo;
    const otIp6Address *address;
    OtRtosApi_lock();
    otCoapMessageSetPayloadMarker(element->responseMessage);
    error = otMessageAppend(element->responseMessage, data, length);
    OtRtosApi_unlock();
    otEXPECT(error == OT_ERROR_NONE);
    memset(&messageInfo, 0, sizeof(otMessageInfo));
    OtRtosApi_lock();
    address = otThreadGetMeshLocalEid(OtInstance_get());
    OtRtosApi_unlock();
    messageInfo.mSockAddr = *address;
    messageInfo.mSockPort = OT_DEFAULT_COAP_PORT;
    messageInfo.mPeerAddr = element->messageInfo.address;
    messageInfo.mPeerPort = element->messageInfo.port;
    infoIp6Address("Sending Response from:", messageInfo.mSockAddr);
    infoIp6Address("-------------------To:", messageInfo.mPeerAddr);
    OtRtosApi_lock();
    error = otCoapSendResponse(OtInstance_get(), element->responseMessage, &messageInfo);
    OtRtosApi_unlock();
    otEXPECT(error == OT_ERROR_NONE);

exit:
    if (error != OT_ERROR_NONE)
    {
        otMessageFree(element->responseMessage);
    }
}

// Docs on oad.h
void sendRequest(targetQElement_t *element, otCoapType type, otCoapCode code, const char* uri, otCoapResponseHandler handler)
{
    otError error = OT_ERROR_NONE;
    otMessage *requestMessage = NULL;
    otMessageInfo messageInfo;
    otInstance *instance = OtInstance_get();
    const otIp6Address *address;
    OtRtosApi_lock();
    requestMessage = otCoapNewMessage(instance, NULL);
    OtRtosApi_unlock();
    otEXPECT_ACTION(requestMessage != NULL, error = OT_ERROR_NO_BUFS);
    OtRtosApi_lock();
    otCoapMessageInit(requestMessage, type, code);
    otCoapMessageGenerateToken(requestMessage, DEFAULT_COAP_HEADER_TOKEN_LEN);
    error = otCoapMessageAppendUriPathOptions(requestMessage, uri);
    OtRtosApi_unlock();
    otEXPECT(error == OT_ERROR_NONE);
    OtRtosApi_lock();
    otCoapMessageSetPayloadMarker(requestMessage);
    error = otMessageAppend(requestMessage, element->message, element->length);
    OtRtosApi_unlock(); 
    otEXPECT(error == OT_ERROR_NONE);
    memset(&messageInfo, 0, sizeof(messageInfo));
    address = otThreadGetMeshLocalEid(OtInstance_get());
    messageInfo.mSockAddr = *address;
    messageInfo.mSockPort = OT_DEFAULT_COAP_PORT;
    messageInfo.mPeerAddr = element->messageInfo.address;
    messageInfo.mPeerPort = element->messageInfo.port;
    infoIp6Address("Sending Request from:", messageInfo.mSockAddr);
    infoIp6Address("------------------To:", messageInfo.mPeerAddr);
    OtRtosApi_lock();
    error = otCoapSendRequest(instance, requestMessage, &messageInfo, handler, NULL);
    OtRtosApi_unlock();

exit:
    if (error != OT_ERROR_NONE && requestMessage != NULL)
    {
        logMessage("Send Request fail: %s", otThreadErrorToString(error));
        OtRtosApi_lock();
        otMessageFree(requestMessage);
        OtRtosApi_unlock();
    }
}

/**
 * @fn setupCoapResource
 *
 * @brief Sets up the Server CoAP Resources
 *
 * @param instance      the OT Instance
 * @param oadResource   a pointer to the OT Coap Resource to register
 *
 * @return otError (OT_ERROR_NONE in case of success)
 */
static otError setupCoapResource(otInstance *instance, otCoapResource *oadResource)
{
    otError error = OT_ERROR_NONE;
    OtRtosApi_lock();
    error = otCoapStart(instance, OT_DEFAULT_COAP_PORT);
    OtRtosApi_unlock();
    otEXPECT(OT_ERROR_NONE == error);

    OtRtosApi_lock();
    otCoapAddResource(instance, oadResource);
    OtRtosApi_unlock();
exit:
    return error;
}

/**
 * @fn handleNotify
 *
 * @brief Callback function for CoAP resource oad/ntf
 * 
 * @param context       A pointer to the context information.
 * @param message       A pointer to the message.
 * @param messageInfo   A pointer to the message info.
 *
 * @return None
 */
static void handleNotify(void* context, otMessage* message, const otMessageInfo* messageInfo)
{
    logMessage("Notify message received");
    uint8_t stat = 1;
    otError error;
    otMessage* responseMessage = NULL;
    responseMessage = otCoapNewMessage((otInstance*)context, NULL);
    otEXPECT_ACTION(responseMessage != NULL, stat = 0);
    error = otCoapMessageInitResponse(responseMessage, message, OT_COAP_TYPE_ACKNOWLEDGMENT, OT_COAP_CODE_VALID);
    otEXPECT_ACTION(error == OT_ERROR_NONE, stat = 0);
    stat = enqueMessage(NotifyReq, context, message, messageInfo, responseMessage);

exit:
    if (stat == 0)
    {
        logMessage("DL Abort - Enqueue Notify");
        OAD_abort();
    }
}

/**
 * @fn processNotify
 *
 * @brief Process the Notify Request, and calculate the blocks for the new image.
 *
 * @param element A pointer to the queue element
 *
 * @return The number of block of the new image.
 *          0 if the image notification is rejected.
 */
static uint32_t processNotify(targetQElement_t* element)
{
    uint32_t blocks;
    notifyResponse_t response;
    if (OADStorageInit() == 0)
    {
        logMessage("Can't open Storage");
        response.status = 0;
        response.imageID = element->message[0];
        sendResponse(element, (uint8_t*)&response, (uint16_t)sizeof(notifyResponse_t));
        return 0;
    }
    blocks = isValidNewImage((oadImagePayload_t*)(&element->message[1]));
    // Fill download info
    downloadInfo.imageID = element->message[0];
    downloadInfo.totalBlocks = blocks;
    downloadInfo.distributorInfo = element->messageInfo;
    downloadInfo.currentBlock = 0;
    // Write to NVS The infos of the new image
    logMessage("New Image Blocks: %d", blocks);
    OAD_infoSet(&element->message[0], sizeof(notifyRequest_t), NVS_NTF_REQ);
    OAD_infoSet(&element->messageInfo, sizeof(addressInfo_t), NVS_ADDR_INFO);
    OAD_infoSet(&blocks, sizeof(uint32_t), NVS_BLOCK_COUNT);
    response.status = (blocks != 0);
    response.imageID = element->message[0];
    sendResponse(element, (uint8_t*)&response, (uint16_t)sizeof(notifyResponse_t));
    return blocks;
}

/**
 * @fn handleFirmwareVersion
 *
 * @brief Callback function for CoAP resource uri/fwv
 *
 * @param context       A pointer to the context information.
 * @param message       A pointer to the message.
 * @param messageInfo   A pointer to the message info.
 *
 * @return None
 */
static void handleFirmwareVersion(void* context, otMessage* message, const otMessageInfo* messageInfo)
{
    uint8_t status = 1;
    otError error;
    otMessage *responseMessage = NULL;
    responseMessage = otCoapNewMessage((otInstance*)context, NULL);
    otEXPECT_ACTION(responseMessage != NULL, status = 0);
    error = otCoapMessageInitResponse(responseMessage, message, OT_COAP_TYPE_ACKNOWLEDGMENT, OT_COAP_CODE_VALID);
    otEXPECT_ACTION(error == OT_ERROR_NONE, status = 1);
    status = enqueMessage(FirmwareReq, context, message, messageInfo, responseMessage);

exit:
    if (status == 0)
    {
        logMessage("DL Abort - Enqueue Firmware");
        OAD_abort();
    }
}


static void getFirmwareVersion(char* firmwareVersion)
{
    snprintf(firmwareVersion, 32, "sv:%-4s bv:MB", APP_SOFTWARE_VERSION);
}

static void processFirmwareVersion(targetQElement_t* element)
{
    char firmwareVersion[32] = {0};
    getFirmwareVersion(firmwareVersion);
    
    uint16_t len = strlen(firmwareVersion);
    
    sendResponse(element, (uint8_t*)firmwareVersion, len);
}

/**
 * @fn blockRequestCallback
 *
 * @brief Callback on response to sendImageBlockRequest.
 *          It creates an OAD_event for processing the block received.
 *
 * @param context       A pointer to the context information.
 * @param message       A pointer to the message.
 * @param messageInfo   A pointer to the message info.
 * @param result        Request result as otError
 *
 * @return None 
 */
static void blockRequestCallback(void *context, otMessage *message, const otMessageInfo *messageInfo, otError result)
{
    if (result != OT_ERROR_NONE)
    {
        logMessage("Error on block request callback: %s", otThreadErrorToString(result));
        // TOSEE: Pause OAD? Retry Registration?
        OAD_abort();
        return;
    }
    uint8_t status = 1;
    otCoapCode code = otCoapMessageGetCode(message);
    if (code >= OT_COAP_CODE_RESPONSE_MIN && code <= OT_COAP_CODE_CONTENT)
    {
        status = enqueMessage(ImageBlockReq, context, message, messageInfo, NULL);
        if (status == 0)
        {
            logMessage("DL Abort - enqueue");
            OAD_abort();
        }
    }
    else if (code >= OT_COAP_CODE_BAD_REQUEST && code <= OT_COAP_CODE_UNSUPPORTED_FORMAT)
    {
        logMessage("DL Abort - CoAP Error: %d", FORMAT_COAP_CODE(code));
        OAD_abort();
    }
}

/**
 * @fn processImageBlock
 *
 * @brief Process a received block (check, store and request the next one).
 *
 * @param element A pointer to the queue element.
 *
 * @return status (success/fail)
 */
static uint8_t processImageBlock(targetQElement_t* element)
{
    imgBlockResponse_t* response = (imgBlockResponse_t*)element->message;
    logMessage("BlockResponse: {ID: %d, INDX: %d}", response->imageID, response->blockNumber);
    if (response->imageID != downloadInfo.imageID)
    {
        logMessage("Invalid Block Image ID: rec=%d req=%d, discarding", response->imageID, downloadInfo.imageID);
        // TOSEE: Add Abort here(?)
        OAD_abort();
        return 0;
    }
    if (response->blockNumber != downloadInfo.currentBlock)
    {
        logMessage("Invalid Block Number: rec=%d req=%d, discarding", response->blockNumber, downloadInfo.currentBlock);
        // TOSEE: Try send another request? Maybe max counter
        OAD_abort();
        return 0;
    }
    uint8_t status;
    status = writeImageBlock(response);
    if (status != Success)
    {
        logMessage("Can't write block image, aborting");
        OAD_abort();
        return status;
    }
    // Check if we paused the download
    downloadInfo.currentBlock = downloadInfo.currentBlock + 1;
    if (downloadInfo.currentBlock >= downloadInfo.totalBlocks)
    {
        logMessage("Dowload Completed");
        status = finalizeDownload();
        // If the process went all ok, the system will reboot and not arrive here.
        logMessage("Error on finalizing: %d", status);
        return status;
    }
    sendImageBlockRequest(element);
    return status;
}

/**
 * @fn writeImageBlock
 *
 * @brief Write a block to storage
 *
 * @param response The message containing the block info and data.
 *
 * @return status (success/fail)
 */
static uint8_t writeImageBlock(imgBlockResponse_t* response)
{
    uint8_t status;
    status = storageWriteBlock(response->blockNumber, response->data, (uint16_t)OAD_BLOCK_SIZE);
    // Update NVS values
    OAD_infoSet((void*)(&response->blockNumber), sizeof(uint32_t), NVS_LAST_BLOCK);
    return status;
}

/**
 * @fn sendRegistration
 *
 * @brief Send the registration message in broadcast.
 *
 * @return None
 */
static void sendRegistration(void)
{
    // Broadcast message
    logMessage("Sending registration message");
    otIp6Address destination = {
        .mFields.m8 = {
            0xff, 0x03, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x02,
        }
    };
    const otIp6Address* address;
    regMessage_t message;
    targetQElement_t element;
    OtRtosApi_lock();
    address = otThreadGetMeshLocalEid(OtInstance_get());
    memcpy(&message.ipAddress, address, sizeof(otIp6Address));
    OtRtosApi_unlock();
    getFirmwareVersion(message.version);
    memcpy(&message.imageID, oad_image_header.h.imgID, sizeof(message.imageID));
    message.platformType = ChipInfo_GetChipType();
    element.message = (uint8_t*)&message;
    element.length = sizeof(message);
    element.messageInfo.address = destination;
    element.messageInfo.port = OT_DEFAULT_COAP_PORT;
    sendRequest(&element, OT_COAP_TYPE_CONFIRMABLE, OT_COAP_CODE_PUT, REG_URI, registrationCallback);
}

/**
 * @fn registrationCallback
 *
 * @brief Registartion Request Callback. Check if its been registered.
 *
 * @param context       A pointer to the context information.
 * @param message       A pointer to the message.
 * @param messageInfo   A pointer to the message info.
 * @param result        Request result as otError
 *
 * @return None
 */
static void registrationCallback(void *context, otMessage *message, const otMessageInfo *messageInfo, otError result)
{
    if (result != OT_ERROR_NONE)
    {
        logMessage("Error on registration request callback: %s", otThreadErrorToString(result));
        OAD_abort();
        return;
    }
    otCoapCode code = otCoapMessageGetCode(message);
    if (code >= OT_COAP_CODE_RESPONSE_MIN && code <= OT_COAP_CODE_CONTENT)
    {
        logMessage("Device registered");
        // Try resuming a possible paused-by-rebooting OAD
        OAD_resume();
    }
    else if (code >= OT_COAP_CODE_BAD_REQUEST && code <= OT_COAP_CODE_UNSUPPORTED_FORMAT)
    {
        logMessage("Registration Request - CoAP Error: %d", FORMAT_COAP_CODE(code));
        OAD_abort();
    }
}

/**
 * @fn finalizeDownload
 *
 * @brief Finalize the Download and reboot the system.
 *
 * @return None if the system is rebooted,
 *          status if there was an error finalizing OAD.
 */
static uint8_t finalizeDownload()
{
    uint8_t status;
    status = OADStorage_imageFinalize();
    if (status != Success)
    {
        logMessage("Error finalizing downloaded image: %d", status);
        OAD_abort();
        return status;
    }
    OAD_close();
    logMessage("Download Complete. Rebooting");
    vTaskDelay(pdMS_TO_TICKS(1000));
    SysCtrlSystemReset();
    // If the reset failes
    logMessage("Can't Reset Device");
    return Fail;
}
