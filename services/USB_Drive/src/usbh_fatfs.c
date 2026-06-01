#include "usbh_fatfs.h"
#include "system_log.h"
#include "usb_host_device.h" // Device Driver Layer

/* Link the USBH driver to FatFs */
uint8_t retUSBH;        /* Return value for USBH */
char    USBHPath[4];    /* USBH logical drive path */
FATFS   USBHFatFS;      /* File system object for USBH logical drive */
FIL     USBHFile;       /* File object for USBH */
static uint8_t USBH_WorkBuffer[4096]; /* Work buffer for f_mkfs (tối thiểu 512 byte, khuyến nghị 4096) */

/**
 * @brief  Initializes the FatFs file system of USB Host
 */
uint8_t USBH_FATFS_Init(void)
{
  /* Liên kết driver */
  retUSBH = FATFS_LinkDriver(&USBH_Driver, USBHPath);
  if(retUSBH == 0)
  {
    LOG_DEBUG("USBH FATFS Link Driver OK!");

    /* Mount filesystem */
    retUSBH = f_mount(&USBHFatFS, USBHPath, 1);
    if(retUSBH != FR_OK)
    {
      LOG_ERROR("USBH FATFS Mount Failed, Try Format USB Drive!");   

      /* Format nếu mount thất bại */
      retUSBH = f_mkfs(USBHPath, USBH_FORMAT, USBH_CLUSTER_AUTO_SIZE, USBH_WorkBuffer, sizeof(USBH_WorkBuffer));
      if(retUSBH == FR_OK)
      {
        LOG_DEBUG("USBH FATFS Format OK!");

        /* Mount lại sau khi format */
        retUSBH = f_mount(&USBHFatFS, USBHPath, 1);
        if(retUSBH == FR_OK)
        {
          LOG_DEBUG("USBH FATFS Mount OK After Format!");
          return FR_OK;
        }
        else
        {
          LOG_ERROR("USBH FATFS Mount Still Failed After Format!");
          return FR_DISK_ERR;
        }
      }
      else
      {
        LOG_ERROR("USBH FATFS Format Failed!");
      }
    }
    else
    {
      LOG_DEBUG("USBH FATFS Mount OK, Drive Path is: %s", USBHPath);
      return FR_OK;
    }
  }
  else
  {
    LOG_ERROR("USBH FATFS Link Driver Failed!");  
  }
  return FR_DISK_ERR;
}

/**
 * @brief  Denit the FatFs file system of USB Host
 */
void USBH_FATFS_Denit(void)
{
    // 1. Unmount FatFs (ngắt mọi truy cập file)
    f_mount(NULL, USBHPath, 0);

    // 2. Gỡ driver ra khỏi FatFs
    FATFS_UnLinkDriver(USBHPath);
    
    // (Tuỳ chọn) reset lại trạng thái nội bộ
    memset(&USBHFatFS, 0, sizeof(USBHFatFS));
}

/**
 * @brief  Lấy đường dẫn đầy đủ (ghép current dir nếu path tương đối)
 * @param  nPathLifeCycle: Thư mục hiện tại
 * @param  input: Đường dẫn đầu vào (tương đối hoặc tuyệt đối)
 * @param  outFull: Đường dẫn đầy đủ đầu ra
 */
static void USBH_FATFS_ResolvePath(char* nPathLifeCycle, const char *input, char *outFull)
{
    if (input[0] == '/' || (input[0] != '\0' && input[1] == ':'))  // Đường dẫn tuyệt đối
    {
        strncpy(outFull, input, USBH_MAX_PATH_LENGTH - 1);
        outFull[USBH_MAX_PATH_LENGTH - 1] = '\0';
    }
    else
    {
        // Loại bỏ dấu chấm ./ nếu có ở đầu
        if (input[0] == '.' && input[1] == '/')
        {
            input += 2;
        }
        
        // Ghép đường dẫn
        if (nPathLifeCycle[strlen(nPathLifeCycle) - 1] == '/')
        {
            snprintf(outFull, USBH_MAX_PATH_LENGTH, "%s%s", nPathLifeCycle, input);
        }
        else
        {
            snprintf(outFull, USBH_MAX_PATH_LENGTH, "%s/%s", nPathLifeCycle, input);
        }
    }
}

/**
 * @brief  Quay về thư mục cha (cd ..)
 * @param  nPathLifeCycle: Thư mục hiện tại
 */
void USBH_FATFS_ReturnParentDir(char* nPathLifeCycle)
{
    char *lastSlash = strrchr(nPathLifeCycle, '/');
    if (lastSlash && lastSlash != nPathLifeCycle)
    {
        *lastSlash = '\0';
    }
    else
    {
        strncpy(nPathLifeCycle, USBHPath, sizeof(USBHPath) - 2); // Bỏ ký tự '/' cuối cùng
    }
    LOG_DEBUG("USBH Moved up to: %s", nPathLifeCycle);
}

/**
 * @brief  Kiểm tra trạng thái hoạt động của FatFs trên USB Host
 */
void USBH_FATFS_Ping(void)
{
    // Dành cho USB Host: Không cần duy trì trạng thái idle đặc biệt như thẻ SD
    LOG_DEBUG("USBH Ping");
}

/**
 * @brief  FatFs open folder on USB Host
 * @param  dir: Pointer to directory object
 * @param  nPathLifeCycle: Thư mục hiện tại
 * @param  nFolderPath: Đường dẫn thư mục cần tạo
 */
FRESULT USBH_FATFS_OpenDir(DIR* dir, char *nPathLifeCycle, const char* nFolderPath)
{
    /* Check input arguments */
    if( dir == NULL || nPathLifeCycle == NULL || nFolderPath == NULL )
    {
        LOG_ERROR("USBH OpenDir: Invalid arguments provided");
        return FR_INVALID_PARAMETER;
    }
    /* Kiểm tra xem đã nhập vị trí ổ đĩa chưa */
    else if ( strlen(nPathLifeCycle) == 0 && strlen(nFolderPath) != 0 )
    {
        LOG_DEBUG("USBH OpenDir: nPathLifeCycle is empty");
        return FR_INVALID_NAME;
    }

    char laFullPath[USBH_MAX_PATH_LENGTH];
    FRESULT res;
    USBH_FATFS_ResolvePath(nPathLifeCycle, nFolderPath, laFullPath);

    res = f_opendir(dir, laFullPath);
    if (res == FR_OK)
    {
        strncpy(nPathLifeCycle, laFullPath, USBH_MAX_PATH_LENGTH);
        LOG_DEBUG("USBH OpenDir: Opened folder: %s", laFullPath);
    }
    else
    {
        LOG_ERROR("USBH OpenDir: Failed to open folder: %s (err=%d)", laFullPath, res);
        f_closedir(dir);
        return res;
    }
    return FR_OK;
}

/**
 * @brief  FatFs close folder on USB Host
 * @param  dir: Pointer to directory object
 */
FRESULT USBH_FATFS_CloseDir(DIR* dir)
{
    /* Check input arguments */
    if( dir == NULL )
    {
        LOG_ERROR("USBH CloseDir: Invalid arguments provided");
        return FR_INVALID_PARAMETER;
    }

    FRESULT res;
    res = f_closedir(dir);
    if (res == FR_OK)
    {
        LOG_DEBUG("USBH CloseDir: Closed folder successfully");
    }
    else
    {
        LOG_ERROR("USBH CloseDir: Failed to close folder (err=%d)", res);
    }
    return res;
}

/**
 * @brief  Returns the directory resource current folder on USB Host
 * @param  dir: Pointer to directory object
 * @param  nPathLifeCycle: Thư mục hiện tại
 */
FRESULT USBH_FATFS_ListDirResources(DIR* dir, char* nPathLifeCycle)
{
    /* Check input arguments */
    if( dir == NULL || nPathLifeCycle == NULL )
    {
        LOG_ERROR("USBH ListDirResources: Invalid arguments provided");
        return FR_INVALID_PARAMETER;
    }
    else if ( strlen(nPathLifeCycle) == 0 )
    {
        LOG_DEBUG("USBH ListDirResources: nPathLifeCycle is empty");
        return FR_INVALID_NAME;
    }

    FILINFO fno;
    FRESULT res;

    res = f_opendir(dir, nPathLifeCycle);
    if (res == FR_OK)
    {
        LOG_DEBUG("USBH ListDir: Listing root directory:");
        for (;;)
        {
            res = f_readdir(dir, &fno);
            if (res != FR_OK || fno.fname[0] == 0)
            {
                break;
            }

            if (fno.fattrib & AM_DIR)
            {
                LOG_DIR("%s", fno.fname);
            }
            else
            {
                /* Kiểm tra xem file có extension hay không */
                const char* ext = strrchr(fno.fname, '.');
                if ( ext && (*(ext + 1) != '\0') )
                {
                    LOG_FILE("%s (%lu bytes)", fno.fname, fno.fsize);
                }
                else
                {
                    LOG_FILEEX("%s (%lu bytes)", fno.fname, fno.fsize);
                }
            }
        }
        res = f_closedir(dir);
    }
    else
    {
        LOG_ERROR("USBH ListDir: Failed to open directory %s (err=%d)", nPathLifeCycle, res);
    }
    return res;
}

/**
 * @brief  FatFs make folder on USB Host
 * @param  nPathLifeCycle: Thư mục hiện tại
 * @param  nFolderPath: Đường dẫn thư mục cần tạo
 */
FRESULT USBH_FATFS_MakeDir(char *nPathLifeCycle, const char* nFolderPath)
{
    /* Check input arguments */
    if( nPathLifeCycle == NULL || nFolderPath == NULL )
    {
        LOG_ERROR("USBH MakeDir: Invalid arguments provided");
        return FR_INVALID_PARAMETER;
    }
    else if ( strlen(nPathLifeCycle) == 0 )
    {
        LOG_DEBUG("USBH MakeDir: nPathLifeCycle is empty");
        return FR_INVALID_NAME;
    }
    else if( strlen(nFolderPath) == 0 )
    {
        LOG_DEBUG("USBH MakeDir: nFolderPath is empty");
        return FR_INVALID_NAME;
    }

    char laFullPath[USBH_MAX_PATH_LENGTH];
    USBH_FATFS_ResolvePath(nPathLifeCycle, nFolderPath, laFullPath);

    FRESULT res = f_mkdir(laFullPath);
    if (res == FR_OK)
    {
        LOG_INFOR("USBH MakeDir: Created folder: %s", laFullPath);
    }
    else if (res == FR_EXIST)
    {
        LOG_INFOR("USBH MakeDir: Folder already exists: %s", laFullPath);
    }
    else
    {
        LOG_ERROR("USBH MakeDir: Failed to create folder: %s (err=%d)", laFullPath, res);
    }
    return res;
}

/**
 * @brief  FatFs remove folder on USB Host
 * @param  nPathLifeCycle: Thư mục hiện tại
 * @param  nFolderPath: Đường dẫn thư mục cần xoá
 */
FRESULT USBH_FATFS_RemoveDir(char *nPathLifeCycle, const char* nFolderPath)
{
    /* Check input arguments */
    if( nPathLifeCycle == NULL || nFolderPath == NULL )
    {
        LOG_ERROR("USBH RemoveDir: Invalid arguments provided");
        return FR_INVALID_PARAMETER;
    }
    else if ( strlen(nPathLifeCycle) == 0 )
    {
        LOG_DEBUG("USBH RemoveDir: nPathLifeCycle is empty");
        return FR_INVALID_NAME;
    }
    else if( strlen(nFolderPath) == 0 )
    {
        LOG_DEBUG("USBH RemoveDir: nFolderPath is empty");
        return FR_INVALID_NAME;
    }

    char laFullPath[USBH_MAX_PATH_LENGTH];
    USBH_FATFS_ResolvePath(nPathLifeCycle, nFolderPath, laFullPath);

    FRESULT res = f_unlink(laFullPath);
    if (res == FR_OK)
    {
        LOG_INFOR("USBH RemoveDir: Deleted folder: %s", laFullPath);
    }
    else
    {
        LOG_ERROR("USBH RemoveDir: Failed to delete folder: %s (err=%d)", laFullPath, res);
    }
    return res;
}

/**
 * @brief  FatFs create file on USB Host
 * @param  nPathLifeCycle: Thư mục hiện tại
 * @param  nFilePath: Đường dẫn file cần tạo
 */
FRESULT USBH_FATFS_CreateFile(char *nPathLifeCycle, const char* nFilePath)
{
    /* Check input arguments */
    if( nPathLifeCycle == NULL || nFilePath == NULL )
    {
        LOG_ERROR("USBH CreateFile: Invalid arguments provided");
        return FR_INVALID_PARAMETER;
    }
    else if ( strlen(nPathLifeCycle) == 0 )
    {
        LOG_DEBUG("USBH CreateFile: nPathLifeCycle is empty");
        return FR_INVALID_NAME;
    }
    else if( strlen(nFilePath) == 0 )
    {
        LOG_DEBUG("USBH CreateFile: nFilePath is empty");
        return FR_INVALID_NAME;
    }

    char laFullPath[USBH_MAX_PATH_LENGTH];
    USBH_FATFS_ResolvePath(nPathLifeCycle, nFilePath, laFullPath);

    FIL file;
    FRESULT res = f_open(&file, laFullPath, FA_CREATE_ALWAYS | FA_WRITE);
    if (res == FR_OK)
    {
        LOG_INFOR("USBH CreateFile: Created file: %s", laFullPath);
        f_close(&file);
    }
    else
    {
        LOG_ERROR("USBH CreateFile: Failed to create file: %s (err=%d)", laFullPath, res);
    }
    return res;
}

/**
 * @brief  FatFs delete file on USB Host
 * @param  nPathLifeCycle: Thư mục hiện tại
 * @param  nFilePath: Đường dẫn file cần xoá
 */
FRESULT USBH_FATFS_DeleteFile(char *nPathLifeCycle, const char* nFilePath)
{
    /* Check input arguments */
    if( nPathLifeCycle == NULL || nFilePath == NULL )
    {
        LOG_ERROR("USBH DeleteFile: Invalid arguments provided");
        return FR_INVALID_PARAMETER;
    }
    else if ( strlen(nPathLifeCycle) == 0 )
    {
        LOG_DEBUG("USBH DeleteFile: nPathLifeCycle is empty");
        return FR_INVALID_NAME;
    }
    else if( strlen(nFilePath) == 0 )
    {
        LOG_DEBUG("USBH DeleteFile: nFilePath is empty");
        return FR_INVALID_NAME;
    }

    char laFullPath[USBH_MAX_PATH_LENGTH];
    USBH_FATFS_ResolvePath(nPathLifeCycle, nFilePath, laFullPath);

    FRESULT res = f_unlink(laFullPath);
    if (res == FR_OK)
    {
        LOG_INFOR("USBH DeleteFile: Deleted file: %s", laFullPath);
    }
    else
    {
        LOG_ERROR("USBH DeleteFile: Failed to delete file: %s (err=%d)", laFullPath, res);
    }
    return res;
}

/**
 * @brief  FatFs write data to file on USB Host
 * @param  nPathLifeCycle: Thư mục hiện tại
 * @param  nFilePath: Đường dẫn file cần ghi
 * @param  pData: Con trỏ dữ liệu cần ghi
 * @param  nDataLength: Độ dài dữ liệu cần ghi
 */
FRESULT USBH_FATFS_WriteFile(char *nPathLifeCycle, const char* nFilePath, const uint8_t* pData, uint32_t nDataLength)
{
    /* Check input arguments */
    if( nPathLifeCycle == NULL || nFilePath == NULL || pData == NULL )
    {
        LOG_ERROR("USBH WriteFile: Invalid arguments provided");
        return FR_INVALID_PARAMETER;
    }
    else if ( strlen(nPathLifeCycle) == 0 )
    {
        LOG_DEBUG("USBH WriteFile: nPathLifeCycle is empty");
        return FR_INVALID_NAME;
    }
    else if( strlen(nFilePath) == 0 )
    {
        LOG_DEBUG("USBH WriteFile: nFilePath is empty");
        return FR_INVALID_NAME;
    }

    char laFullPath[USBH_MAX_PATH_LENGTH];
    USBH_FATFS_ResolvePath(nPathLifeCycle, nFilePath, laFullPath);

    FIL file;
    UINT bytesWritten;
    FRESULT res;

    res = f_open(&file, laFullPath, FA_OPEN_EXISTING | FA_WRITE);
    if (res == FR_OK)
    {
        res = f_write(&file, pData, nDataLength, &bytesWritten);
        f_close(&file);

        if (res == FR_OK && bytesWritten == nDataLength)
        {
            LOG_INFOR("USBH WriteFile: Wrote %lu bytes to %s", nDataLength, laFullPath);
        }
        else
        {
            LOG_ERROR("USBH WriteFile: Incomplete write (%lu/%lu bytes)", bytesWritten, nDataLength);
        }
    }
    else
    {
        LOG_ERROR("USBH WriteFile: Failed to open %s (err=%d)", laFullPath, res);
    }
    return res;
}

/**
 * @brief  FatFs read data from file on USB Host
 * @param  nPathLifeCycle: Thư mục hiện tại
 * @param  nFilePath: Đường dẫn file cần đọc
 * @param  pData: Con trỏ dữ liệu cần đọc vào
 * @param  nDataLength: Độ dài dữ liệu cần đọc
 */
FRESULT USBH_FATFS_ReadFile(char *nPathLifeCycle, const char* nFilePath, uint8_t* pData, uint32_t nDataLength)
{
    /* Check input arguments */
    if( nPathLifeCycle == NULL || nFilePath == NULL || pData == NULL )
    {
        LOG_ERROR("USBH ReadFile: Invalid arguments provided");
        return FR_INVALID_PARAMETER;
    }
    else if ( strlen(nPathLifeCycle) == 0 )
    {
        LOG_DEBUG("USBH ReadFile: nPathLifeCycle is empty");
        return FR_INVALID_NAME;
    }
    else if( strlen(nFilePath) == 0 )
    {
        LOG_DEBUG("USBH ReadFile: nFilePath is empty");
        return FR_INVALID_NAME;
    }

    char laFullPath[USBH_MAX_PATH_LENGTH];
    USBH_FATFS_ResolvePath(nPathLifeCycle, nFilePath, laFullPath);

    FIL file;
    UINT bytesRead;
    FRESULT res;

    res = f_open(&file, laFullPath, FA_READ);
    if (res == FR_OK)
    {
        res = f_read(&file, pData, nDataLength, &bytesRead);
        f_close(&file);

        if (res == FR_OK)
        {
            LOG_INFOR("USBH ReadFile: Read %lu bytes from %s", bytesRead, laFullPath);
        }
        else
        {
            LOG_ERROR("USBH ReadFile: Failed to read file %s (err=%d)", laFullPath, res);
        }
    }
    else
    {
        LOG_ERROR("USBH ReadFile: Failed to open file %s (err=%d)", laFullPath, res);
    }
    return res;
}

/**
 * @brief  FatFs append data to file on USB Host
 * @param  nPathLifeCycle: Thư mục hiện tại
 * @param  nFilePath: Đường dẫn file cần ghi thêm
 * @param  pData: Con trỏ dữ liệu cần ghi thêm
 * @param  nDataLength: Độ dài dữ liệu cần ghi thêm
 */
FRESULT USBH_FATFS_AppendFile(char *nPathLifeCycle, const char* nFilePath, const uint8_t* pData, uint32_t nDataLength)
{
    /* Check input arguments */
    if( nPathLifeCycle == NULL || nFilePath == NULL || pData == NULL )
    {
        LOG_ERROR("USBH AppendFile: Invalid arguments provided");
        return FR_INVALID_PARAMETER;
    }
    else if ( strlen(nPathLifeCycle) == 0 )
    {
        LOG_DEBUG("USBH AppendFile: nPathLifeCycle is empty");
        return FR_INVALID_NAME;
    }
    else if( strlen(nFilePath) == 0 )
    {
        LOG_DEBUG("USBH AppendFile: nFilePath is empty");
        return FR_INVALID_NAME;
    }

    char laFullPath[USBH_MAX_PATH_LENGTH];
    USBH_FATFS_ResolvePath(nPathLifeCycle, nFilePath, laFullPath);

    FIL file;
    UINT bytesWritten;
    FRESULT res;

    res = f_open(&file, laFullPath, FA_OPEN_APPEND | FA_WRITE);
    if (res == FR_OK)
    {
        res = f_write(&file, pData, nDataLength, &bytesWritten);
        f_close(&file);

        if (res == FR_OK && bytesWritten == nDataLength)
        {
            LOG_INFOR("USBH AppendFile: Appended %lu bytes to %s", nDataLength, laFullPath);
        }
        else
        {
            LOG_ERROR("USBH AppendFile: Failed to append fully (%lu/%lu bytes)", bytesWritten, nDataLength);
        }
    }
    else
    {
        LOG_ERROR("USBH AppendFile: Failed to open file %s (err=%d)", laFullPath, res);
    }
    return res;
}

/**
 * @brief  FatFs rename file or folder on USB Host
 * @param  nPathLifeCycle: Thư mục hiện tại
 * @param  nOldPath: Đường dẫn file hoặc thư mục cũ
 * @param  nNewPath: Đường dẫn file hoặc thư mục mới
 */
FRESULT USBH_FATFS_Rename(char *nPathLifeCycle, const char* nOldPath, const char* nNewPath)
{
    /* Check input arguments */
    if( nPathLifeCycle == NULL || nOldPath == NULL || nNewPath == NULL )
    {
        LOG_ERROR("USBH Rename: Invalid arguments provided");
        return FR_INVALID_PARAMETER;
    }
    else if ( strlen(nPathLifeCycle) == 0 )
    {
        LOG_DEBUG("USBH Rename: nPathLifeCycle is empty");
        return FR_INVALID_NAME;
    }
    else if( strlen(nOldPath) == 0 )
    {
        LOG_DEBUG("USBH Rename: nOldPath is empty");
        return FR_INVALID_NAME;
    }
    else if( strlen(nNewPath) == 0 )
    {
        LOG_DEBUG("USBH Rename: nNewPath is empty");
        return FR_INVALID_NAME;
    }

    char oldFull[USBH_MAX_PATH_LENGTH];
    char newFull[USBH_MAX_PATH_LENGTH];
    USBH_FATFS_ResolvePath(nPathLifeCycle, nOldPath, oldFull);
    USBH_FATFS_ResolvePath(nPathLifeCycle, nNewPath, newFull);

    FRESULT res = f_rename(oldFull, newFull);
    if (res == FR_OK)
    {
        LOG_INFOR("USBH Rename: %s -> %s", oldFull, newFull);
    }
    else
    {
        LOG_ERROR("USBH Rename: Failed (%s -> %s), err=%d", oldFull, newFull, res);
    }
    return res;
}

/**
 * @brief  Copy a single file on USB Host
 * @param  nPathLifeCycle: Thư mục hiện tại
 * @param  src: Đường dẫn file nguồn
 * @param  dst: Đường dẫn file đích
 */
FRESULT USBH_FATFS_CopyFile(char *nPathLifeCycle, const char *src, const char *dst)
{
    if (nPathLifeCycle == NULL || src == NULL || dst == NULL)
        return FR_INVALID_PARAMETER;

    char srcFull[USBH_MAX_PATH_LENGTH];
    char dstFull[USBH_MAX_PATH_LENGTH];
    USBH_FATFS_ResolvePath(nPathLifeCycle, src, srcFull);
    USBH_FATFS_ResolvePath(nPathLifeCycle, dst, dstFull);

    FIL srcFile, dstFile;
    FRESULT res;
    UINT br, bw;
    BYTE buffer[512];  // bộ đệm tạm

    res = f_open(&srcFile, srcFull, FA_READ);
    if (res != FR_OK) 
    {
        LOG_ERROR("USBH CopyFile: Cannot open source %s (err=%d)", srcFull, res);
        return res;
    }

    res = f_open(&dstFile, dstFull, FA_CREATE_ALWAYS | FA_WRITE);
    if (res != FR_OK) 
    {
        LOG_ERROR("USBH CopyFile: Cannot create destination %s (err=%d)", dstFull, res);
        f_close(&srcFile);
        return res;
    }

    do 
    {
        res = f_read(&srcFile, buffer, sizeof(buffer), &br);
        if (res != FR_OK || br == 0)
        {
            break;
        }

        res = f_write(&dstFile, buffer, br, &bw);
        if (res != FR_OK || bw < br)
        {
            LOG_ERROR("USBH CopyFile: Write error to %s (err=%d)", dstFull, res);
            break;
        }
    } while (br > 0);

    f_close(&srcFile);
    f_close(&dstFile);

    if (res == FR_OK)
    {
        LOG_INFOR("USBH CopyFile: %s -> %s done", srcFull, dstFull);
    } 
    else
    {
        LOG_ERROR("USBH CopyFile: Failed to copy %s -> %s (err=%d)", srcFull, dstFull, res);
    }
        
    return res;
}

/**
 * @brief  Copy a directory (recursively) on USB Host
 * @param  nPathLifeCycle: Thư mục hiện tại
 * @param  src: Đường dẫn thư mục nguồn
 * @param  dst: Đường dẫn thư mục đích
 */
FRESULT USBH_FATFS_CopyDir(char *nPathLifeCycle, const char *src, const char *dst)
{
    if (nPathLifeCycle == NULL || src == NULL || dst == NULL)
        return FR_INVALID_PARAMETER;

    char srcFull[USBH_MAX_PATH_LENGTH];
    char dstFull[USBH_MAX_PATH_LENGTH];
    USBH_FATFS_ResolvePath(nPathLifeCycle, src, srcFull);
    USBH_FATFS_ResolvePath(nPathLifeCycle, dst, dstFull);

    FRESULT res = f_mkdir(dstFull);
    if (res != FR_OK && res != FR_EXIST) 
    {
        LOG_ERROR("USBH CopyDir: Cannot create destination %s (err=%d)", dstFull, res);
        return res;
    }

    DIR dir;
    FILINFO fno;
    res = f_opendir(&dir, srcFull);
    if (res != FR_OK) 
    {
        LOG_ERROR("USBH CopyDir: Cannot open source dir %s (err=%d)", srcFull, res);
        return res;
    }

    while (1) 
    {
        res = f_readdir(&dir, &fno);
        if (res != FR_OK || fno.fname[0] == 0)
            break;

        if (fno.fattrib & AM_DIR) 
        {
            if (strcmp(fno.fname, ".") == 0 || strcmp(fno.fname, "..") == 0)
                continue;

            char subSrc[USBH_MAX_PATH_LENGTH];
            char subDst[USBH_MAX_PATH_LENGTH];
            snprintf(subSrc, sizeof(subSrc), "%s/%s", srcFull, fno.fname);
            snprintf(subDst, sizeof(subDst), "%s/%s", dstFull, fno.fname);

            res = USBH_FATFS_CopyDir(nPathLifeCycle, subSrc, subDst);
            if (res != FR_OK)
                break;
        } 
        else 
        {
            char srcFile[USBH_MAX_PATH_LENGTH];
            char dstFile[USBH_MAX_PATH_LENGTH];
            snprintf(srcFile, sizeof(srcFile), "%s/%s", srcFull, fno.fname);
            snprintf(dstFile, sizeof(dstFile), "%s/%s", dstFull, fno.fname);

            res = USBH_FATFS_CopyFile(nPathLifeCycle, srcFile, dstFile);
            if (res != FR_OK)
                break;
        }
    }

    f_closedir(&dir);

    if (res == FR_OK)
        LOG_INFOR("USBH CopyDir: %s -> %s done", srcFull, dstFull);
    else
        LOG_ERROR("USBH CopyDir: %s -> %s failed (err=%d)", srcFull, dstFull, res);

    return res;
}

static USB_Drive_State_e sg_USB_Drive_State = USB_DRIVE_STATE_TOTAL;

USB_Drive_State_e USB_Drive_GetState(void)
{
    return sg_USB_Drive_State;
}

void USB_Drive_Poll(void)
{
    // 1. Pump the USB Host Core library background process
    USB_Host_Device_Process();

    bool isConnected = USB_Host_Device_IsConnected();
    bool isClassActive = USB_Host_Device_IsClassActive();

    if (isConnected)
    {
        if (sg_USB_Drive_State == USB_DRIVE_STATE_TOTAL ||
            sg_USB_Drive_State == USB_DRIVE_STATE_REMOVE)
        {
            sg_USB_Drive_State = USB_DRIVE_STATE_INSERT;
            LOG_DEBUG("[USB Service] Device physically connected.");
        }
        
        if (isClassActive && sg_USB_Drive_State == USB_DRIVE_STATE_INSERT)
        {
            USB_Host_DeviceInfo_t devInfo;
            USB_Host_Device_GetInfo(&devInfo);
            
            if (devInfo.bDeviceClass == 0x08) // Mass Storage
            {
                LOG_DEBUG("[USB Service] Mass Storage class active. Mounting...");
                if (USBH_FATFS_Init() == FR_OK)
                {
                    sg_USB_Drive_State = USB_DRIVE_STATE_SUCCESS;
                    LOG_INFOR("[USB Service] FatFS Mounted OK.");
                }
                else
                {
                    sg_USB_Drive_State = USB_DRIVE_STATE_FAILED;
                    LOG_ERROR("[USB Service] FatFS Mount failed.");
                }
            }
            else
            {
                sg_USB_Drive_State = USB_DRIVE_STATE_FAILED;
                LOG_WARNING("[USB Service] Connected USB is not a Mass Storage drive.");
            }
        }
    }
    else
    {
        if (sg_USB_Drive_State != USB_DRIVE_STATE_REMOVE &&
            sg_USB_Drive_State != USB_DRIVE_STATE_TOTAL)
        {
            sg_USB_Drive_State = USB_DRIVE_STATE_REMOVE;
            LOG_WARNING("[USB Service] Device disconnected. Unmounting...");
            
            USBH_FATFS_Denit();
            
            sg_USB_Drive_State = USB_DRIVE_STATE_TOTAL;
        }
    }
}

/**
 * @brief  Initialize USB Host drive service
 */
void USB_Drive_Init(void)
{
    sg_USB_Drive_State = USB_DRIVE_STATE_TOTAL;
    if (USB_Host_Device_Init())
    {
        LOG_INFOR("[USB Service] Device initialized successfully.");
    }
    else
    {
        LOG_ERROR("[USB Service] Device initialization failed.");
    }
}

