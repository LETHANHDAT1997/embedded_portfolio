#ifndef __APPLICATION_PROCESS_H
#define __APPLICATION_PROCESS_H

#ifdef __cplusplus
extern "C" {
#endif

#include "system_manager.h"
#include "system_log.h"
#include "system_utility.h"
#include "middlewares_support.h"
#include "services_support.h"
#include "libraries_support.h"

// Xử lý trạng thái SDCard
void Application_SDCardState_Polling(void);

// Tính toán và hiển thị góc từ dữ liệu cảm biến
void Orientation_Calculate(void);

// Mở thư mục từ SD Card
void Application_OpenDir_From_SDCard(void);
// Tạo thư mục từ SD Card
void Application_MakeDir_From_SDCard(void);
// Xóa thư mục từ SD Card
void Application_RemoveDir_From_SDCard(void);
// Tạo tệp từ SD Card
void Application_CreateFile_From_SDCard(void);
// Xuất thông tin thư mục
void Application_ListDirResources(void);
// Xóa tệp từ SD Card
void Application_DeleteFile(void);
// Polling xử lí theo Queue trả về từ System Manager
void Application_Process_Queue_From_SystemManager(void);

#ifdef __cplusplus
}
#endif

#endif // __APPLICATION_PROCESS_H
