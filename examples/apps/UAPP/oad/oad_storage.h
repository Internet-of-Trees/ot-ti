#ifndef OAD_STORAGE_H
#define OAD_STORAGE_H

#include <stdint.h>
#include <stdbool.h>

//#include <oad_image_header.h>

// Image payload identify
typedef struct __attribute__((packed))
{
    uint8_t   imageID[8];
    uint8_t   bimVersion;
    uint8_t   metaVersion;
    uint32_t  crc32;
    uint8_t   imageType;
    uint8_t   imageNumber;
    uint32_t  length;
    uint8_t   softwareVersion[4];
} oadImagePayload_t;

typedef enum
{
    Success,
    Fail,
    CrcError,
    FlashError,
    Abort,
    Reject
} storageStatus_e;

/**
 * @fn OADStorageInit
 *
 * @brief Initialize the OAD Storage on External Flash
 *
 * @return status (init success/failure)
 */
uint8_t OADStorageInit(void);

/**
 * @fn OADStorageClose
 *
 * @brief Close the OAD Storage (ext. flash)
 *
 * @return None
 */
void OADStorageClose(void);

/**
 * @fn OADStorage_imageFinalize
 *
 * @brief Check the validity of the recent downloaded image.
 *
 * @return status (image valid/invalid)
 */
storageStatus_e OADStorage_imageFinalize(void);

/**
 * @fn isValidNewImage
 *
 * @brief Checks if a notify message contains a compatible image info.
 *
 * @param data The notify packet data
 *
 * @return The size in blocks of the image notified.
 *          0 is the image is not compatible.
 */
uint32_t isValidNewImage(oadImagePayload_t *data);

/**
 * @fn storageWriteBlock
 *
 * @brief Writes a block image on storage.
 *          The Header is first copied on RAM, so it can be checked and the moved to ext. flash.
 *
 * @param blockNumber   The block number [0, totalBlock - 1]
 * @param data          The block data
 * @param length        The block data size
 *
 * @return status (write success/error)
 */
uint8_t storageWriteBlock(uint32_t blockNumber, uint8_t* data, uint16_t length);

#endif // OAD_STORAGE_H
