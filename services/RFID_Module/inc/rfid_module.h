/**
 * @file rfid_service.h
 * @brief Lớp trung gian quản lý chức năng đọc thẻ từ
 */
#ifndef RFID_MODULE_H
#define RFID_MODULE_H

#include <stdint.h>
#include <stdbool.h>

// Định nghĩa các mã lỗi ở mức độ ứng dụng (dễ hiểu hơn)
typedef enum {
    RFID_APP_OK = 0,
    RFID_APP_NO_CARD,
    RFID_APP_INIT_ERROR,
    RFID_APP_READ_ERROR
} RFID_Status_t;

// Cấu trúc lưu trữ thông tin thẻ trả về cho Application
typedef struct {
    uint8_t uid[4];
    bool is_authorized; // Đã được xác thực hay chưa
} RFID_CardInfo_t;

// Các hàm API giao tiếp với Application
RFID_Status_t RFID_Service_Init(void);
RFID_Status_t RFID_Service_CheckAndReadCard(RFID_CardInfo_t *card_info, bool wait_for_removal);

#endif /* RFID_SERVICE_H */