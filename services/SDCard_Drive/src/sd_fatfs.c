#include "sd_fatfs.h"
#include "system_log.h"
#include "sdcard_device.h" // Device Driver Layer

/* Link the SD Card driver to FatFs */
uint8_t retSD;              /* Return value for SD */
char    SDPath[4];          /* SD logical drive path */
FATFS   SDFatFS;            /* File system object for SD logical drive */
uint8_t WorkBuffer[4096];   /* Work buffer for f_mkfs (tối thiểu 512 byte, khuyến nghị 4096) */

/**
 * @brief  Initializes the FatFs file system of SD Card
 */
uint8_t SDCard_FATFS_Init(void)
{
  /* Liên kết driver */
  retSD = FATFS_LinkDriver(&SD_Driver, SDPath);
  if(retSD == 0)
  {
    LOG_DEBUG("FATFS Link Driver OK!");

    /* Mount filesystem */
    retSD = f_mount(&SDFatFS, SDPath, 1);
    if(retSD != FR_OK)
    {
      LOG_ERROR("FATFS Mount Failed, Try Format SD Card!");   

      /* Format nếu mount thất bại */
      retSD = f_mkfs(SDPath, SDCARD_FORMAT, SDCARD_CLUSTER_AUTO_SIZE, WorkBuffer, sizeof(WorkBuffer));
      if(retSD == FR_OK)
      {
        LOG_DEBUG("FATFS Format OK!");

        /* Mount lại sau khi format */
        retSD = f_mount(&SDFatFS, SDPath, 1);
        if(retSD == FR_OK)
        {
          // strncpy(nPathLifeCycle, SDPath, sizeof(SDPath) - 1);
          LOG_DEBUG("FATFS Mount OK After Format!");
          return FR_OK;
        }
        else
        {
          LOG_ERROR("FATFS Mount Still Failed After Format!");
          return FR_DISK_ERR;
        }
      }
      else
      {
        LOG_ERROR("FATFS Format Failed!");
      }
    }
    else
    {
      // strncpy(nPathLifeCycle, SDPath, sizeof(SDPath) - 1);
      LOG_DEBUG("FATFS Mount OK, Drive Path is: %s", SDPath);
      return FR_OK;
    }
  }
  else
  {
    LOG_ERROR("FATFS Link Driver Failed!");  
  }
  return FR_DISK_ERR;
}

/**
 * @brief  Denit the FatFs file system of SD Card
 */
void SDCard_FATFS_Denit(void)
{
    // 1. Unmount FatFs (ngắt mọi truy cập file)
    f_mount(NULL, SDPath, 0);

    // 2. Gỡ driver ra khỏi FatFs
    FATFS_UnLinkDriver(SDPath);
    
    // (Tuỳ chọn) reset lại trạng thái nội bộ
    memset(&SDFatFS, 0, sizeof(SDFatFS));
}

/**
 * @brief  Đặt thư mục hiện tại
 * @param  nPathLifeCycle: Thư mục hiện tại
 * @param  path: Đường dẫn mới
 */
// static void SDCard_FATFS_SetCurrentDir(char* nPathLifeCycle, const char *path)
// {
//     strncpy(nPathLifeCycle, path, sizeof(nPathLifeCycle) - 1);
//     nPathLifeCycle[sizeof(nPathLifeCycle) - 1] = '\0';
// }

/**
 * @brief  Lấy đường dẫn đầy đủ (ghép current dir nếu path tương đối)
 * @param  nPathLifeCycle: Thư mục hiện tại
 * @param  input: Đường dẫn đầu vào (tương đối hoặc tuyệt đối)
 * @param  outFull: Đường dẫn đầy đủ đầu ra
 */
static void SDCard_FATFS_ResolvePath(char* nPathLifeCycle, const char *input, char *outFull)
{
    if (input[1] == ':' || input[0] == '/' || input[0] == '.')  // Đường dẫn tuyệt đối
    {
        snprintf(outFull, SDCARD_MAX_PATH_LENGTH, "%s/%s", nPathLifeCycle, input[1]);
        // strncpy(nPathLifeCycle, outFull, SDCARD_MAX_PATH_LENGTH);
    }
    else
    {
        snprintf(outFull, SDCARD_MAX_PATH_LENGTH, "%s/%s", nPathLifeCycle, input);
        // strncpy(nPathLifeCycle, outFull, SDCARD_MAX_PATH_LENGTH);
    }
}

/**
 * @brief  Quay về thư mục cha (cd ..)
 * @param  nPathLifeCycle: Thư mục hiện tại
 */
void SDCard_FATFS_ReturnParentDir(char* nPathLifeCycle)
{
    char *lastSlash = strrchr(nPathLifeCycle, '/');
    if (lastSlash && lastSlash != nPathLifeCycle)
    {
        *lastSlash = '\0';
    }
    else
    {
        strncpy(nPathLifeCycle, SDPath, sizeof(SDPath) - 2); // Bỏ ký tự '/' cuối cùng
    }
    LOG_DEBUG("Moved up to: %s", nPathLifeCycle);
}

/**
 * @brief  FatFs open folder on SD Card
 * @param  dir: Pointer to directory object
 * @param  nPathLifeCycle: Thư mục hiện tại
 * @param  nFolderPath: Đường dẫn thư mục cần tạo
 */
FRESULT SDCard_FATFS_OpenDir(DIR* dir, char *nPathLifeCycle, const char* nFolderPath)
{
    /* Check input arguments */
    if( dir == NULL || nPathLifeCycle == NULL || nFolderPath == NULL )
    {
        LOG_ERROR("OpenDir: Invalid arguments provided");
        return FR_INVALID_PARAMETER;
    }
    /* Kiểm tra xem đã nhập vị trí ổ đĩa chưa, nếu chưa có ổ đĩa mà đã có đường path thư mục thì không hợp lệ */
    else if (   strlen(nPathLifeCycle) == 0 &&
                strlen(nFolderPath) != 0
            )
    {
        LOG_DEBUG("OpenDir: nPathLifeCycle is empty");
        return FR_INVALID_NAME;
    }

    char laFullPath[SDCARD_MAX_PATH_LENGTH];
    FRESULT res;
    SDCard_FATFS_ResolvePath(nPathLifeCycle, nFolderPath, laFullPath);

    res = f_opendir(dir, laFullPath);
    if (res == FR_OK)
    {
        strncpy(nPathLifeCycle, laFullPath, SDCARD_MAX_PATH_LENGTH);
        LOG_DEBUG("OpenDir: Opened folder: %s", laFullPath);
    }
    else
    {
        LOG_ERROR("OpenDir: Failed to open folder: %s (err=%d)", laFullPath, res);
        f_closedir(dir);
        return res;
    }
    return FR_OK;
}

/**
 * @brief  FatFs close folder on SD Card
 * @param  dir: Pointer to directory object
 */
FRESULT SDCard_FATFS_CloseDir(DIR* dir)
{
    /* Check input arguments */
    if( dir == NULL )
    {
        LOG_ERROR("CloseDir: Invalid arguments provided");
        return FR_INVALID_PARAMETER;
    }

    FRESULT res;

    res = f_closedir(dir);
    if (res == FR_OK)
    {
        LOG_DEBUG("CloseDir: Closed folder successfully");
    }
    else
    {
        LOG_ERROR("CloseDir: Failed to close folder (err=%d)", res);
    }
    return res;
}

/**
 * @brief  Returns the directory resource current folder on SD Card
 * @param  dir: Pointer to directory object
 * @param  nPathLifeCycle: Thư mục hiện tại
 */
FRESULT SDCard_FATFS_ListDirResources(DIR* dir, char* nPathLifeCycle)
{
    /* Check input arguments */
    if( dir == NULL || nPathLifeCycle == NULL )
    {
        LOG_ERROR("CloseDir: Invalid arguments provided");
        return FR_INVALID_PARAMETER;
    }
    else if ( strlen(nPathLifeCycle) == 0 )
    {
        LOG_DEBUG("ListDir: nPathLifeCycle is empty");
        return FR_INVALID_NAME;
    }

    FILINFO fno;
    FRESULT res;

    res = f_opendir(dir, nPathLifeCycle);
    if (res == FR_OK)
    {
        LOG_DEBUG("ListDir: Listing root directory:");
        for (;;)
        {
            res = f_readdir(dir, &fno);
            if (res != FR_OK || fno.fname[0] == 0)
            {
                break;
            }
            else
            {
              // Do nothing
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
        LOG_ERROR("ListDir: Failed to open directory %s (err=%d)", nPathLifeCycle, res);
    }
    return res;
}

/**
 * @brief  FatFs make folder on SD Card
 * @param  nPathLifeCycle: Thư mục hiện tại
 * @param  nFolderPath: Đường dẫn thư mục cần tạo
 */
FRESULT SDCard_FATFS_MakeDir(char *nPathLifeCycle, const char* nFolderPath)
{
    /* Check input arguments */
    if( nPathLifeCycle == NULL || nFolderPath == NULL )
    {
        LOG_ERROR("CloseDir: Invalid arguments provided");
        return FR_INVALID_PARAMETER;
    }
    else if ( strlen(nPathLifeCycle) == 0 )
    {
        LOG_DEBUG("ListDir: nPathLifeCycle is empty");
        return FR_INVALID_NAME;
    }
    else if( strlen(nFolderPath) == 0 )
    {
        LOG_DEBUG("ListDir: nFolderPath is empty");
        return FR_INVALID_NAME;
    }

    char laFullPath[SDCARD_MAX_PATH_LENGTH];
    SDCard_FATFS_ResolvePath(nPathLifeCycle, nFolderPath, laFullPath);

    FRESULT res = f_mkdir(laFullPath);
    if (res == FR_OK)
    {
        LOG_INFOR("MakeDir: Created folder: %s", laFullPath);
    }
    else if (res == FR_EXIST)
    {
        LOG_INFOR("MakeDir: Folder already exists: %s", laFullPath);
    }
    else
    {
        LOG_ERROR("MakeDir: Failed to create folder: %s (err=%d)", laFullPath, res);
    }
    return res;
}

/**
 * @brief  FatFs remove folder on SD Card
 * @param  nPathLifeCycle: Thư mục hiện tại
 * @param  nFolderPath: Đường dẫn thư mục cần xoá
 */
FRESULT SDCard_FATFS_RemoveDir(char *nPathLifeCycle, const char* nFolderPath)
{
    /* Check input arguments */
    if( nPathLifeCycle == NULL || nFolderPath == NULL )
    {
        LOG_ERROR("CloseDir: Invalid arguments provided");
        return FR_INVALID_PARAMETER;
    }
    else if ( strlen(nPathLifeCycle) == 0 )
    {
        LOG_DEBUG("ListDir: nPathLifeCycle is empty");
        return FR_INVALID_NAME;
    }
    else if( strlen(nFolderPath) == 0 )
    {
        LOG_DEBUG("ListDir: nFolderPath is empty");
        return FR_INVALID_NAME;
    }

    char laFullPath[SDCARD_MAX_PATH_LENGTH];
    SDCard_FATFS_ResolvePath(nPathLifeCycle, nFolderPath, laFullPath);

    FRESULT res = f_unlink(laFullPath);
    if (res == FR_OK)
    {
        LOG_INFOR("RemoveDir: Deleted folder: %s", laFullPath);
    }
    else
    {
        LOG_ERROR("RemoveDir: Failed to delete folder: %s (err=%d)", laFullPath, res);
    }
    return res;
}

/**
 * @brief  FatFs create file on SD Card
 * @param  nPathLifeCycle: Thư mục hiện tại
 * @param  nFilePath: Đường dẫn file cần tạo
 */
FRESULT SDCard_FATFS_CreateFile(char *nPathLifeCycle, const char* nFilePath)
{
    /* Check input arguments */
    if( nPathLifeCycle == NULL || nFilePath == NULL )
    {
        LOG_ERROR("CloseDir: Invalid arguments provided");
        return FR_INVALID_PARAMETER;
    }
    else if ( strlen(nPathLifeCycle) == 0 )
    {
        LOG_DEBUG("ListDir: nPathLifeCycle is empty");
        return FR_INVALID_NAME;
    }
    else if( strlen(nFilePath) == 0 )
    {
        LOG_DEBUG("ListDir: nFilePath is empty");
        return FR_INVALID_NAME;
    }

    char laFullPath[SDCARD_MAX_PATH_LENGTH];
    SDCard_FATFS_ResolvePath(nPathLifeCycle, nFilePath, laFullPath);

    FIL file;
    FRESULT res = f_open(&file, laFullPath, FA_CREATE_ALWAYS | FA_WRITE);
    if (res == FR_OK)
    {
        LOG_INFOR("CreateFile: Created file: %s", laFullPath);
        f_close(&file);
    }
    else
    {
        LOG_ERROR("CreateFile: Failed to create file: %s (err=%d)", laFullPath, res);
    }
    return res;
}

/**
 * @brief  FatFs delete file on SD Card
 * @param  nPathLifeCycle: Thư mục hiện tại
 * @param  nFilePath: Đường dẫn file cần xoá
 */
FRESULT SDCard_FATFS_DeleteFile(char *nPathLifeCycle, const char* nFilePath)
{
    /* Check input arguments */
    if( nPathLifeCycle == NULL || nFilePath == NULL )
    {
        LOG_ERROR("CloseDir: Invalid arguments provided");
        return FR_INVALID_PARAMETER;
    }
    else if ( strlen(nPathLifeCycle) == 0 )
    {
        LOG_DEBUG("ListDir: nPathLifeCycle is empty");
        return FR_INVALID_NAME;
    }
    else if( strlen(nFilePath) == 0 )
    {
        LOG_DEBUG("ListDir: nFilePath is empty");
        return FR_INVALID_NAME;
    }

    char laFullPath[SDCARD_MAX_PATH_LENGTH];
    SDCard_FATFS_ResolvePath(nPathLifeCycle, nFilePath, laFullPath);

    FRESULT res = f_unlink(laFullPath);
    if (res == FR_OK)
    {
        LOG_INFOR("DeleteFile: Deleted file: %s", laFullPath);
    }
    else
    {
        LOG_ERROR("DeleteFile: Failed to delete file: %s (err=%d)", laFullPath, res);
    }
    return res;
}

/**
 * @brief  FatFs write data to file on SD Card
 * @param  nPathLifeCycle: Thư mục hiện tại
 * @param  nFilePath: Đường dẫn file cần ghi
 * @param  pData: Con trỏ dữ liệu cần ghi
 * @param  nDataLength: Độ dài dữ liệu cần ghi
 */
FRESULT SDCard_FATFS_WriteFile(char *nPathLifeCycle, const char* nFilePath, const uint8_t* pData, uint32_t nDataLength)
{

    /* Check input arguments */
    if( nPathLifeCycle == NULL || nFilePath == NULL || pData == NULL )
    {
        LOG_ERROR("WriteFile: Invalid arguments provided");
        return FR_INVALID_PARAMETER;
    }
    else if ( strlen(nPathLifeCycle) == 0 )
    {
        LOG_DEBUG("WriteFile: nPathLifeCycle is empty");
        return FR_INVALID_NAME;
    }
    else if( strlen(nFilePath) == 0 )
    {
        LOG_DEBUG("WriteFile: nFilePath is empty");
        return FR_INVALID_NAME;
    }

    char laFullPath[SDCARD_MAX_PATH_LENGTH];
    SDCard_FATFS_ResolvePath(nPathLifeCycle, nFilePath, laFullPath);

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
            LOG_INFOR("WriteFile: Wrote %lu bytes to %s", nDataLength, laFullPath);
        }
        else
        {
            LOG_ERROR("WriteFile: Incomplete write (%lu/%lu bytes)", bytesWritten, nDataLength);
        }
    }
    else
    {
        LOG_ERROR("WriteFile: Failed to open %s (err=%d)", laFullPath, res);
    }
    return res;
}

/**
 * @brief  FatFs read data from file on SD Card
 * @param  nPathLifeCycle: Thư mục hiện tại
 * @param  nFilePath: Đường dẫn file cần đọc
 * @param  pData: Con trỏ dữ liệu cần đọc vào
 * @param  nDataLength: Độ dài dữ liệu cần đọc
 */
FRESULT SDCard_FATFS_ReadFile(char *nPathLifeCycle, const char* nFilePath, uint8_t* pData, uint32_t nDataLength)
{
    /* Check input arguments */
    if( nPathLifeCycle == NULL || nFilePath == NULL || pData == NULL )
    {
        LOG_ERROR("WriteFile: Invalid arguments provided");
        return FR_INVALID_PARAMETER;
    }
    else if ( strlen(nPathLifeCycle) == 0 )
    {
        LOG_DEBUG("WriteFile: nPathLifeCycle is empty");
        return FR_INVALID_NAME;
    }
    else if( strlen(nFilePath) == 0 )
    {
        LOG_DEBUG("WriteFile: nFilePath is empty");
        return FR_INVALID_NAME;
    }

    char laFullPath[SDCARD_MAX_PATH_LENGTH];
    SDCard_FATFS_ResolvePath(nPathLifeCycle, nFilePath, laFullPath);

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
            LOG_INFOR("ReadFile: Read %lu bytes from %s", bytesRead, laFullPath);
        }
        else
        {
            LOG_ERROR("ReadFile: Failed to read file %s (err=%d)", laFullPath, res);
        }
    }
    else
    {
        LOG_ERROR("ReadFile: Failed to open file %s (err=%d)", laFullPath, res);
    }
    return res;
}

/**
 * @brief  FatFs append data to file on SD Card
 * @param  nPathLifeCycle: Thư mục hiện tại
 * @param  nFilePath: Đường dẫn file cần ghi thêm
 * @param  pData: Con trỏ dữ liệu cần ghi thêm
 * @param  nDataLength: Độ dài dữ liệu cần ghi thêm
 */
FRESULT SDCard_FATFS_AppendFile(char *nPathLifeCycle, const char* nFilePath, const uint8_t* pData, uint32_t nDataLength)
{
    /* Check input arguments */
    if( nPathLifeCycle == NULL || nFilePath == NULL || pData == NULL )
    {
        LOG_ERROR("WriteFile: Invalid arguments provided");
        return FR_INVALID_PARAMETER;
    }
    else if ( strlen(nPathLifeCycle) == 0 )
    {
        LOG_DEBUG("WriteFile: nPathLifeCycle is empty");
        return FR_INVALID_NAME;
    }
    else if( strlen(nFilePath) == 0 )
    {
        LOG_DEBUG("WriteFile: nFilePath is empty");
        return FR_INVALID_NAME;
    }

    char laFullPath[SDCARD_MAX_PATH_LENGTH];
    SDCard_FATFS_ResolvePath(nPathLifeCycle, nFilePath, laFullPath);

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
            LOG_INFOR("AppendFile: Appended %lu bytes to %s", nDataLength, laFullPath);
        }
        else
        {
            LOG_ERROR("AppendFile: Failed to append fully (%lu/%lu bytes)", bytesWritten, nDataLength);
        }
    }
    else
    {
        LOG_ERROR("AppendFile: Failed to open file %s (err=%d)", laFullPath, res);
    }
    return res;
}

/**
 * @brief  FatFs rename file or folder on SD Card
 * @param  nPathLifeCycle: Thư mục hiện tại
 * @param  nOldPath: Đường dẫn file hoặc thư mục cũ
 * @param  nNewPath: Đường dẫn file hoặc thư mục mới
 */
FRESULT SDCard_FATFS_Rename(char *nPathLifeCycle, const char* nOldPath, const char* nNewPath)
{
    /* Check input arguments */
    if( nPathLifeCycle == NULL || nOldPath == NULL || nNewPath == NULL )
    {
        LOG_ERROR("WriteFile: Invalid arguments provided");
        return FR_INVALID_PARAMETER;
    }
    else if ( strlen(nPathLifeCycle) == 0 )
    {
        LOG_DEBUG("WriteFile: nPathLifeCycle is empty");
        return FR_INVALID_NAME;
    }
    else if( strlen(nOldPath) == 0 )
    {
        LOG_DEBUG("WriteFile: nOldPath is empty");
        return FR_INVALID_NAME;
    }
    else if( strlen(nNewPath) == 0 )
    {
        LOG_DEBUG("WriteFile: nFilePath is empty");
        return FR_INVALID_NAME;
    }

    char oldFull[SDCARD_MAX_PATH_LENGTH];
    char newFull[SDCARD_MAX_PATH_LENGTH];
    SDCard_FATFS_ResolvePath(nPathLifeCycle, nOldPath, oldFull);
    SDCard_FATFS_ResolvePath(nPathLifeCycle, nNewPath, newFull);

    FRESULT res = f_rename(oldFull, newFull);
    if (res == FR_OK)
    {
        LOG_INFOR("Rename: %s -> %s", oldFull, newFull);
    }
    else
    {
        LOG_ERROR("Rename: Failed (%s -> %s), err=%d", oldFull, newFull, res);
    }
    return res;
}

/**
 * @brief  Copy a single file on SD Card
 * @param  nPathLifeCycle: Thư mục hiện tại
 * @param  src: Đường dẫn file nguồn
 * @param  dst: Đường dẫn file đích
 */
FRESULT SDCard_FATFS_CopyFile(char *nPathLifeCycle, const char *src, const char *dst)
{
    if (nPathLifeCycle == NULL || src == NULL || dst == NULL)
        return FR_INVALID_PARAMETER;

    char srcFull[SDCARD_MAX_PATH_LENGTH];
    char dstFull[SDCARD_MAX_PATH_LENGTH];
    SDCard_FATFS_ResolvePath(nPathLifeCycle, src, srcFull);
    SDCard_FATFS_ResolvePath(nPathLifeCycle, dst, dstFull);

    FIL srcFile, dstFile;
    FRESULT res;
    UINT br, bw;
    BYTE buffer[512];  // bộ đệm tạm

    res = f_open(&srcFile, srcFull, FA_READ);
    if (res != FR_OK) 
    {
        LOG_ERROR("CopyFile: Cannot open source %s (err=%d)", srcFull, res);
        return res;
    }

    res = f_open(&dstFile, dstFull, FA_CREATE_ALWAYS | FA_WRITE);
    if (res != FR_OK) 
    {
        LOG_ERROR("CopyFile: Cannot create destination %s (err=%d)", dstFull, res);
        f_close(&srcFile);
        return res;
    }

    do 
    {
        res = f_read(&srcFile, buffer, sizeof(buffer), &br);
        if (res != FR_OK || br == 0)
        {
            LOG_ERROR("CopyFile: Read ended to %s (err=%d)", dstFull, res);
            break;
        }

        res = f_write(&dstFile, buffer, br, &bw);
        if (res != FR_OK || bw < br)
        {
            LOG_ERROR("CopyFile: Write error to %s (err=%d)", dstFull, res);
            break;
        }
    } while (br > 0);

    f_close(&srcFile);
    f_close(&dstFile);

    if (res == FR_OK)
    {
        LOG_INFOR("CopyFile: %s -> %s", srcFull, dstFull);
    } 
    else
    {
        LOG_ERROR("CopyFile: Failed to copy %s -> %s (err=%d)", srcFull, dstFull, res);
    }
        
    return res;
}

/**
 * @brief  Copy a directory (recursively) on SD Card
 * @param  nPathLifeCycle: Thư mục hiện tại
 * @param  src: Đường dẫn thư mục nguồn
 * @param  dst: Đường dẫn thư mục đích
 */
FRESULT SDCard_FATFS_CopyDir(char *nPathLifeCycle, const char *src, const char *dst)
{
    if (nPathLifeCycle == NULL || src == NULL || dst == NULL)
        return FR_INVALID_PARAMETER;

    char srcFull[SDCARD_MAX_PATH_LENGTH];
    char dstFull[SDCARD_MAX_PATH_LENGTH];
    SDCard_FATFS_ResolvePath(nPathLifeCycle, src, srcFull);
    SDCard_FATFS_ResolvePath(nPathLifeCycle, dst, dstFull);

    FRESULT res = f_mkdir(dstFull);
    if (res != FR_OK && res != FR_EXIST) 
    {
        LOG_ERROR("CopyDir: Cannot create destination %s (err=%d)", dstFull, res);
        return res;
    }

    DIR dir;
    FILINFO fno;
    res = f_opendir(&dir, srcFull);
    if (res != FR_OK) 
    {
        LOG_ERROR("CopyDir: Cannot open source dir %s (err=%d)", srcFull, res);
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

            char subSrc[SDCARD_MAX_PATH_LENGTH];
            char subDst[SDCARD_MAX_PATH_LENGTH];
            snprintf(subSrc, sizeof(subSrc), "%s/%s", srcFull, fno.fname);
            snprintf(subDst, sizeof(subDst), "%s/%s", dstFull, fno.fname);

            res = SDCard_FATFS_CopyDir(nPathLifeCycle, subSrc, subDst);
            if (res != FR_OK)
                break;
        } 
        else 
        {
            char srcFile[SDCARD_MAX_PATH_LENGTH];
            char dstFile[SDCARD_MAX_PATH_LENGTH];
            snprintf(srcFile, sizeof(srcFile), "%s/%s", srcFull, fno.fname);
            snprintf(dstFile, sizeof(dstFile), "%s/%s", dstFull, fno.fname);

            res = SDCard_FATFS_CopyFile(nPathLifeCycle, srcFile, dstFile);
            if (res != FR_OK)
                break;
        }
    }

    f_closedir(&dir);

    if (res == FR_OK)
        LOG_INFOR("CopyDir: %s -> %s done", srcFull, dstFull);
    else
        LOG_ERROR("CopyDir: %s -> %s failed (err=%d)", srcFull, dstFull, res);

    return res;
}

static SDCard_Drive_State_e sg_SDCard_Drive_State = SD_DRIVE_STATE_TOTAL;

SDCard_Drive_State_e SDCard_Drive_GetState(void)
{
    return sg_SDCard_Drive_State;
}

void SDCard_Drive_Poll(void)
{
    bool isPresent = SDCard_Device_IsPresent();

    if (isPresent)
    {
        if (sg_SDCard_Drive_State != SD_DRIVE_STATE_INSERT &&
            sg_SDCard_Drive_State != SD_DRIVE_STATE_FAILED &&
            sg_SDCard_Drive_State != SD_DRIVE_STATE_SUCCESS)
        {
            sg_SDCard_Drive_State = SD_DRIVE_STATE_INSERT;
            LOG_DEBUG("[SD Service] Card insertion detected. Mounting...");
            
            if (SDCard_FATFS_Init() == FR_OK)
            {
                sg_SDCard_Drive_State = SD_DRIVE_STATE_SUCCESS;
                LOG_INFOR("[SD Service] FatFS Mounted OK.");
            }
            else
            {
                sg_SDCard_Drive_State = SD_DRIVE_STATE_FAILED;
                LOG_ERROR("[SD Service] FatFS Mount failed.");
            }
        }
    }
    else
    {
        if (sg_SDCard_Drive_State != SD_DRIVE_STATE_REMOVE &&
            sg_SDCard_Drive_State != SD_DRIVE_STATE_TOTAL)
        {
            sg_SDCard_Drive_State = SD_DRIVE_STATE_REMOVE;
            LOG_WARNING("[SD Service] Card removal detected. Unmounting...");
            
            SDCard_FATFS_Denit();
            
            sg_SDCard_Drive_State = SD_DRIVE_STATE_TOTAL;
        }
    }
}

/**
 * @brief  Initialize SD Card drive service
 */
void SDCard_Drive_Init(void)
{
    sg_SDCard_Drive_State = SD_DRIVE_STATE_TOTAL;
    if (SDCard_Device_Init())
    {
        LOG_INFOR("[SD Service] Device initialized successfully.");
    }
    else
    {
        LOG_ERROR("[SD Service] Device initialization failed.");
    }
}

