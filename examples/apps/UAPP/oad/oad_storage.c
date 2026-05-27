// Includes
#include <string.h>
// tbs
#include <ti/sysbios/knl/Task.h>



#include "task.h"
#include "mqueue.h"
#include <stdarg.h>

#include <ti/devices/DeviceFamily.h>
#include DeviceFamily_constructPath(driverlib/flash.h)

#include "oad.h"
#include "crc32.h"
#include "ext_flash_layout.h"
#include "flash_interface.h"
#include "oad_image_header.h"
#include "utils/debug.h"
#include "oad_storage.h"
#include "ti/drivers/NVS.h"
#include "ti_drivers_config.h"

#define MCUBOOT_IMG_MAGIC 0x96f3b83d

#define HAL_FLASH_WORD_SIZE 4

#define OAD_PROFILE_VERSION 0x01

extern NVS_Handle nvsHandleInternal;

static uint8_t validateImageID(oadImagePayload_t *data);
static uint8_t findExtMetaPage(void);
static uint8_t findCurrentImageHdr(void);

static uint32_t flashPageSize;
static uint32_t flashNumPages;

// Infos of image in download
uint16_t metaPage = 0;
static uint32_t imageAddress = 0;
static uint16_t imagePage = 0;
static uint32_t candidateImageLength = 0xFFFFFFFF;
static uint32_t candidateImageType = 0xFFFFFFFF;
static imgHdr_t candidateImageHeader;
static uint8_t headerBlocksCount = 0;
static uint32_t currentBlock;
static uint32_t totalBlocks;
static uint16_t bytesPerBlock = OAD_BLOCK_SIZE;


// should be good
uint8_t OADStorageInit(void)
{
    if (flash_open() == false)
    {
        logMessage("Can't open flash");
        return 0;
    }
    // if (hasExternalFlash() == false)
    // {
    //     logMessage("Can't perform OAD without ext flash");
    //     flash_close();
    //     return 0;
    // }
    flashPageSize = FlashSectorSizeGet();
    flashNumPages = FlashSizeGet() / flashPageSize;
    logMessage("OAD Storage initialized");
    return 1;
}

// should be good
void OADStorageClose(void)
{
    logMessage("Closing OAD Storage");
    if(oadNvsHandle != NULL)
    {
        NVS_close(oadNvsHandle);
        oadNvsHandle = NULL;
    }
    return;
}

// should be good
storageStatus_e OADStorageErasePage(uint32_t page)
{
    storageStatus_e status = Success;
    uint8_t flashStat;
    page += imagePage;
    flashStat = eraseFlashPg(page);
    if (flashStat != FLASH_SUCCESS)
    {
        status = FlashError;
    }
    return status;
}

// should be good
storageStatus_e OADStorage_imageFinalize(void)
{
    storageStatus_e status = Success;
    uint8_t flashStat = FLASH_FAILURE;
    status = crcCheck();
    if (status != Success)
    {
        return status;
    }
    imgFixedHdr_t storedHeader;
    flashStat = readFlashPg(imagePage, 0, (uint8_t*)&storedHeader, OAD_IMG_HDR_LEN);
    if (flashStat != FLASH_SUCCESS)
    {
        logMessage("Can't read fixed header");
        return FlashError;
    }
    ExtImageInfo_t extHeader;
    memcpy((uint8_t*)&extHeader, (uint8_t*)&storedHeader, EFL_META_COPY_SZ);
    uint8_t extImageID[] = OAD_EXTFL_ID_VAL;
    memcpy((uint8_t*)&extHeader, extImageID, OAD_IMG_ID_LEN);
    extHeader.extFlAddr = imageAddress;
    extHeader.counter =  0x00000000;
    if (candidateImageType >= OAD_IMG_TYPE_APP && candidateImageType <= OAD_IMG_TYPE_APPSTACKLIB)
    {
        extHeader.fixedHdr.imgCpStat = NEED_COPY;
        extHeader.fixedHdr.crcStat = CRC_VALID;
    }
    eraseFlashPg(metaPage);
    flashStat = writeFlashPg(metaPage, 0, (uint8_t*)&extHeader, sizeof(ExtImageInfo_t));
    if (flashStat != FLASH_SUCCESS)
    {
        logMessage("Can't write ext header");
        return FlashError;
    }
    return Success;
}

// Docs on oad_storage.h
int32_t isValidNewImage(oadImagePayload_t *data)
{
    uint32_t status = 0;
    // Check imageID
    status = validateImageID(data);
    if (status == 0)
    {
        return status;
    }
    if (prepareOadSlot() == FLASH_FAILURE)
    {
        return 0;
    }
    candidateImageLength = data->length;
    candidateImageType = data->imageType;
    totalBlocks = candidateImageLength / bytesPerBlock;
    if (candidateImageLength % bytesPerBlock != 0)
    {   // Round Up
        totalBlocks += 1;
    }
    headerBlocksCount = (sizeof(imgHdr_t) / (bytesPerBlock)) + (sizeof(imgHdr_t) % (bytesPerBlock) != 0);
    logMessage("ImgLength: %ld, Blocks: %ld, HeaderBlocks: %ld",candidateImageLength, totalBlocks, headerBlocksCount);
    return totalBlocks;
}

/**
 * @fn validateImageID
 *
 * @brief Checks the compatibility between the candidate image (BIM_VER, IMAGE_ID, IMG_TYPE, META_VER)
 *
 * @param data The candidate image header data
 *
 * @return 1 If the image is compatible, 0 otherwise.
 */
static uint8_t validateImageID(oadImagePayload_t *data)
{
    if (data->imageType == OAD_IMG_TYPE_BIM)
    {
        logMessage("BIM Upgrade not supported yet.");
        return 0;
    }
    else if (data->imageType < OAD_IMG_TYPE_APP || data->imageType > OAD_IMG_TYPE_APPSTACKLIB)
    {
        logMessage("Image type not supported: %d", data->imageType);
        return 0;
    }

    logMessage("Image ID validated!");
    return 1;
}


// should be good
static uint8_t prepareDownloadSlot(void)
{
    NVS_Attrs regionAttrs;
    int_fast16_t status;
    
    NVS_getAttrs(nvsHandleInternal, &regionAttrs);
    
    logMessage("Erasing On-Chip Download Slot (Size: %d bytes)", regionAttrs.regionSize);
   
    // start address of B section
    status = NVS_erase(nvsHandleInternal, 0, regionAttrs.regionSize);
    
    if (status != NVS_STATUS_SUCCESS)
    {
        logMessage("Errore: Impossibile cancellare la Flash Interna!");
        return FLASH_FAILURE; // Usa il tuo codice di errore
    }
    
    return FLASH_SUCCESS;
}
// should be good
static uint8_t findCurrentImageHdr()
{
    uint8_t currentPage;
    for (currentPage = 0; currentPage < flashNumPages; currentPage++)
    {
        uint8_t imageID[] = OAD_IMG_ID_VAL;
        uint8_t imagevmID[] = OAD_EXTFL_ID_VAL;
        uint8_t imageIDReceived[OAD_IMG_ID_LEN];
        uint32_t* pageAddress = (uint32_t*)FLASH_ADDRESS(currentPage, 0);
        memcpy(imageIDReceived, pageAddress, OAD_IMG_ID_LEN);
        if (memcmp(&imageID, imageIDReceived, OAD_IMG_ID_LEN) == 0 ||
            memcmp(&imagevmID, imageIDReceived, OAD_IMG_ID_LEN) == 0)
        {
            uint8_t imageType;
            pageAddress = (uint32_t*)FLASH_ADDRESS(currentPage, IMG_TYPE_OFFSET);
            memcpy(&imageType, pageAddress, sizeof(imageType));
            if (imageType >= OAD_IMG_TYPE_APP && imageType <= OAD_IMG_TYPE_APPSTACKLIB)
            {
                // We should have only APP Images
                return currentPage;
            }
        }
    }
    logMessage("Can't find current Image Header");
    return OAD_IMG_PG_INVALID;
}

// Assicurati che il file conosca l'Handle NVS che abbiamo aperto nell'altra funzione
extern NVS_Handle oadNvsHandle; 

uint8_t storageWriteBlock(uint32_t blockNumber, uint8_t* data, uint16_t length)
{
    int_fast16_t flashStat;
    
    uint32_t offset = blockNumber * bytesPerBlock;

    logMessage("Writing Block %lu all'offset 0x%08lX (Len: %d)", blockNumber, offset, length);

    flashStat = NVS_write(oadNvsHandle, offset, data, length, NVS_WRITE_POST_VERIFY);

    if (flashStat != NVS_STATUS_SUCCESS)
    {
        logMessage("Error on writing image block to flash (NVS Status: %d)", flashStat);
        return FLASH_FAILURE; 
    }

    return FLASH_SUCCESS; 
}

