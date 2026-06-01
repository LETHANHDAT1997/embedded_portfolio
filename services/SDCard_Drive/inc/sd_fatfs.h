/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file   sd_fatfs.h
  * @brief  Header for SD Card fatfs applications
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __SD_FATFS_H
#define __SD_FATFS_H
#ifdef __cplusplus
 extern "C" {
#endif

#include "sd_diskio.h" 

#define SDCARD_FORMAT               FM_FAT32
#define SDCARD_CLUSTER_AUTO_SIZE    0         // FatFs sẽ tự chọn kích thước tối ưu.
#define SDCARD_MAX_PATH_LENGTH      100

extern uint8_t  retSD;      /* Return value for SD */
extern char     SDPath[4];  /* SD logical drive path */
extern FATFS    SDFatFS;    /* File system object for SD logical drive */

/**
 * @brief  Initializes the FatFs file system of SD Card
 */
uint8_t SDCard_FATFS_Init(void);

/**
 * @brief  Denit the FatFs file system of SD Card
 */
void SDCard_FATFS_Denit(void);

/**
 * @brief  Quay về thư mục cha (cd ..)
 * @param  nPathLifeCycle: Thư mục hiện tại
 */
void SDCard_FATFS_ReturnParentDir(char* nPathLifeCycle);

/**
 * @brief  Kiểm tra trạng thái hoạt động của FatFs trên SD Card
 * SDCard có chế độ idle không hoạt động để tiết kiệm năng lượng, hàm này dùng để giữ cho SDCard luôn tỉnh táo
 */
void SDCard_FATFS_Ping(void);

/**
 * @brief  FatFs open folder on SD Card
 * @param  dir: Pointer to directory object
 * @param  nPathLifeCycle: Thư mục hiện tại
 * @param  nFolderPath: Đường dẫn thư mục cần tạo
 */
FRESULT SDCard_FATFS_OpenDir(DIR* dir, char *nPathLifeCycle, const char* nFolderPath);

/**
 * @brief  FatFs close folder on SD Card
 * @param  dir: Pointer to directory object
 */
FRESULT SDCard_FATFS_CloseDir(DIR* dir);

/**
 * @brief  Returns the directory resource current folder on SD Card
 * @param  dir: Pointer to directory object
 * @param  nPathLifeCycle: Thư mục hiện tại
 */
FRESULT SDCard_FATFS_ListDirResources(DIR* dir, char* nPathLifeCycle);

/**
 * @brief  FatFs make folder on SD Card
 * @param  nPathLifeCycle: Thư mục hiện tại
 * @param  nFolderPath: Đường dẫn thư mục cần tạo
 */
FRESULT SDCard_FATFS_MakeDir(char *nPathLifeCycle, const char* nFolderPath);

/**
 * @brief  FatFs remove folder on SD Card
 * @param  nPathLifeCycle: Thư mục hiện tại
 * @param  nFolderPath: Đường dẫn thư mục cần xoá
 */
FRESULT SDCard_FATFS_RemoveDir(char *nPathLifeCycle, const char* nFolderPath);

/**
 * @brief  FatFs create file on SD Card
 * @param  nPathLifeCycle: Thư mục hiện tại
 * @param  nFilePath: Đường dẫn file cần tạo
 */
FRESULT SDCard_FATFS_CreateFile(char *nPathLifeCycle, const char* nFilePath);

/**
 * @brief  FatFs delete file on SD Card
 * @param  nPathLifeCycle: Thư mục hiện tại
 * @param  nFilePath: Đường dẫn file cần xoá
 */
FRESULT SDCard_FATFS_DeleteFile(char *nPathLifeCycle, const char* nFilePath);

/**
 * @brief  FatFs write data to file on SD Card
 * @param  nPathLifeCycle: Thư mục hiện tại
 * @param  nFilePath: Đường dẫn file cần ghi
 * @param  pData: Con trỏ dữ liệu cần ghi
 * @param  nDataLength: Độ dài dữ liệu cần ghi
 */
FRESULT SDCard_FATFS_WriteFile(char *nPathLifeCycle, const char* nFilePath, const uint8_t* pData, uint32_t nDataLength);

/**
 * @brief  FatFs read data from file on SD Card
 * @param  nPathLifeCycle: Thư mục hiện tại
 * @param  nFilePath: Đường dẫn file cần đọc
 * @param  pData: Con trỏ dữ liệu cần đọc vào
 * @param  nDataLength: Độ dài dữ liệu cần đọc
 */
FRESULT SDCard_FATFS_ReadFile(char *nPathLifeCycle, const char* nFilePath, uint8_t* pData, uint32_t nDataLength);

/**
 * @brief  FatFs append data to file on SD Card
 * @param  nPathLifeCycle: Thư mục hiện tại
 * @param  nFilePath: Đường dẫn file cần ghi thêm
 * @param  pData: Con trỏ dữ liệu cần ghi thêm
 * @param  nDataLength: Độ dài dữ liệu cần ghi thêm
 */
FRESULT SDCard_FATFS_AppendFile(char *nPathLifeCycle, const char* nFilePath, const uint8_t* pData, uint32_t nDataLength);

/**
 * @brief  FatFs rename file or folder on SD Card
 */
FRESULT SDCard_FATFS_Rename(char *nPathLifeCycle, const char* nOldPath, const char* nNewPath);

typedef enum {
    SD_DRIVE_STATE_SUCCESS = 0,
    SD_DRIVE_STATE_FAILED,
    SD_DRIVE_STATE_INSERT,
    SD_DRIVE_STATE_REMOVE,
    SD_DRIVE_STATE_TOTAL
} SDCard_Drive_State_e;

/**
 * @brief  Initialize SD Card drive service
 */
void SDCard_Drive_Init(void);

/**
 * @brief  Poll SDCard physical status and manage FatFS mount/unmount
 */
void SDCard_Drive_Poll(void);

/**
 * @brief  Get the current SDCard service state
 */
SDCard_Drive_State_e SDCard_Drive_GetState(void);

#ifdef __cplusplus
}
#endif
#endif /*__SD_FATFS_H */
