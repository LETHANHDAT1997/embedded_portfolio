#ifndef __USBH_FATFS_H
#define __USBH_FATFS_H
#ifdef __cplusplus
 extern "C" {
#endif

#include "usbh_diskio.h" 

#define USBH_FORMAT                 FM_FAT32
#define USBH_CLUSTER_AUTO_SIZE      0         // FatFs sẽ tự chọn kích thước tối ưu.
#define USBH_MAX_PATH_LENGTH        100

extern uint8_t  retUSBH;        /* Return value for USBH */
extern char     USBHPath[4];    /* USBH logical drive path */
extern FATFS    USBHFatFS;      /* File system object for USBH logical drive */
extern FIL      USBHFile;       /* File object for USBH */

/**
 * @brief  Initializes the FatFs file system of USB Host
 */
uint8_t USBH_FATFS_Init(void);

/**
 * @brief  Denit the FatFs file system of USB Host
 */
void USBH_FATFS_Denit(void);

/**
 * @brief  Quay về thư mục cha (cd ..)
 * @param  nPathLifeCycle: Thư mục hiện tại
 */
void USBH_FATFS_ReturnParentDir(char* nPathLifeCycle);

/**
 * @brief  Kiểm tra trạng thái hoạt động của FatFs trên USB Host
 */
void USBH_FATFS_Ping(void);

/**
 * @brief  FatFs open folder on USB Host
 * @param  dir: Pointer to directory object
 * @param  nPathLifeCycle: Thư mục hiện tại
 * @param  nFolderPath: Đường dẫn thư mục cần tạo
 */
FRESULT USBH_FATFS_OpenDir(DIR* dir, char *nPathLifeCycle, const char* nFolderPath);

/**
 * @brief  FatFs close folder on USB Host
 * @param  dir: Pointer to directory object
 */
FRESULT USBH_FATFS_CloseDir(DIR* dir);

/**
 * @brief  Returns the directory resource current folder on USB Host
 * @param  dir: Pointer to directory object
 * @param  nPathLifeCycle: Thư mục hiện tại
 */
FRESULT USBH_FATFS_ListDirResources(DIR* dir, char* nPathLifeCycle);

/**
 * @brief  FatFs make folder on USB Host
 * @param  nPathLifeCycle: Thư mục hiện tại
 * @param  nFolderPath: Đường dẫn thư mục cần tạo
 */
FRESULT USBH_FATFS_MakeDir(char *nPathLifeCycle, const char* nFolderPath);

/**
 * @brief  FatFs remove folder on USB Host
 * @param  nPathLifeCycle: Thư mục hiện tại
 * @param  nFolderPath: Đường dẫn thư mục cần xoá
 */
FRESULT USBH_FATFS_RemoveDir(char *nPathLifeCycle, const char* nFolderPath);

/**
 * @brief  FatFs create file on USB Host
 * @param  nPathLifeCycle: Thư mục hiện tại
 * @param  nFilePath: Đường dẫn file cần tạo
 */
FRESULT USBH_FATFS_CreateFile(char *nPathLifeCycle, const char* nFilePath);

/**
 * @brief  FatFs delete file on USB Host
 * @param  nPathLifeCycle: Thư mục hiện tại
 * @param  nFilePath: Đường dẫn file cần xoá
 */
FRESULT USBH_FATFS_DeleteFile(char *nPathLifeCycle, const char* nFilePath);

/**
 * @brief  FatFs write data to file on USB Host
 * @param  nPathLifeCycle: Thư mục hiện tại
 * @param  nFilePath: Đường dẫn file cần ghi
 * @param  pData: Con trỏ dữ liệu cần ghi
 * @param  nDataLength: Độ dài dữ liệu cần ghi
 */
FRESULT USBH_FATFS_WriteFile(char *nPathLifeCycle, const char* nFilePath, const uint8_t* pData, uint32_t nDataLength);

/**
 * @brief  FatFs read data from file on USB Host
 * @param  nPathLifeCycle: Thư mục hiện tại
 * @param  nFilePath: Đường dẫn file cần đọc
 * @param  pData: Con trỏ dữ liệu cần đọc vào
 * @param  nDataLength: Độ dài dữ liệu cần đọc
 */
FRESULT USBH_FATFS_ReadFile(char *nPathLifeCycle, const char* nFilePath, uint8_t* pData, uint32_t nDataLength);

/**
 * @brief  FatFs append data to file on USB Host
 * @param  nPathLifeCycle: Thư mục hiện tại
 * @param  nFilePath: Đường dẫn file cần ghi thêm
 * @param  pData: Con trỏ dữ liệu cần ghi thêm
 * @param  nDataLength: Độ dài dữ liệu cần ghi thêm
 */
FRESULT USBH_FATFS_AppendFile(char *nPathLifeCycle, const char* nFilePath, const uint8_t* pData, uint32_t nDataLength);

/**
 * @brief  FatFs rename file or folder on USB Host
 * @param  nPathLifeCycle: Thư mục hiện tại
 * @param  nOldPath: Đường dẫn file hoặc thư mục cũ
 * @param  nNewPath: Đường dẫn file hoặc thư mục mới
 */
FRESULT USBH_FATFS_Rename(char *nPathLifeCycle, const char* nOldPath, const char* nNewPath);

/**
 * @brief  Copy a single file on USB Host
 */
FRESULT USBH_FATFS_CopyFile(char *nPathLifeCycle, const char *src, const char *dst);

/**
 * @brief  Copy a directory (recursively) on USB Host
 */
FRESULT USBH_FATFS_CopyDir(char *nPathLifeCycle, const char *src, const char *dst);

typedef enum {
    USB_DRIVE_STATE_SUCCESS = 0,
    USB_DRIVE_STATE_FAILED,
    USB_DRIVE_STATE_INSERT,
    USB_DRIVE_STATE_REMOVE,
    USB_DRIVE_STATE_TOTAL
} USB_Drive_State_e;

/**
 * @brief  Poll USB physical status and manage FatFS mount/unmount
 */
void USB_Drive_Poll(void);

/**
 * @brief  Get the current USB service state
 */
USB_Drive_State_e USB_Drive_GetState(void);

/**
 * @brief  Initialize USB Host drive service
 */
void USB_Drive_Init(void);

#ifdef __cplusplus
}
#endif
#endif /*__USBH_FATFS_H */
