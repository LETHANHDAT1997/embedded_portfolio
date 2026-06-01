/**
 * @file rfid_service.c
 * @brief Triển khai lớp trung gian RFID
 */
#include "rfid_module.h"
#include "devices_support.h"

// Gọi các ngoại vi từ STM32 HAL (chỉ file này cần biết)
RC522_Handle_t        rfid_handle;

// Danh sách thẻ hợp lệ (White-list giả định)
static const uint8_t authorized_cards[2][4] = 
{
    {0xDE, 0xAD, 0xBE, 0xEF},
    {0x12, 0x34, 0x56, 0x78}
};

/**
 * @brief Hàm khởi tạo hệ thống RFID
 */
RFID_Status_t RFID_Service_Init(void)
{
    // 2. Gọi hàm khởi tạo từ Driver
    uint8_t status = RC522_FullInit(&rfid_handle, &rfid_context_sample);
    
    if (status != STATUS_OK) 
    {
        return RFID_APP_INIT_ERROR;
    }
    return RFID_APP_OK;
}

/**
 * @brief Logic nội bộ: Kiểm tra xem thẻ có trong database không
 */
static bool CheckAuthorization(uint8_t *uid)
{
    for (int i = 0; i < 2; i++) 
    {
        if  (   uid[0] == authorized_cards[i][0] &&
                uid[1] == authorized_cards[i][1] &&
                uid[2] == authorized_cards[i][2] &&
                uid[3] == authorized_cards[i][3]
            )
        {
            return true;
        }
    }
    return false;
}

/**
 * @brief Hàm chính gọi từ main: Quét thẻ và trả về kết quả
 */
RFID_Status_t RFID_Service_CheckAndReadCard(RFID_CardInfo_t *card_info, bool wait_for_removal)
{
    // Dùng hàm quét thẻ của Driver
    uint8_t raw_uid[4];
    uint8_t status;
    if (wait_for_removal) 
    {
        status = RC522_DetectionCycle(&rfid_handle, raw_uid);
    } 
    else 
    {
        status = RC522_DetectionNonCycle(&rfid_handle, raw_uid);
    }

    if (status == STATUS_TIMEOUT || status == STATUS_ERROR) 
    {
        return RFID_APP_NO_CARD;
    }

    if (status == STATUS_OK) 
    {
        // Copy UID sang struct của Application
        card_info->uid[0] = raw_uid[0];
        card_info->uid[1] = raw_uid[1];
        card_info->uid[2] = raw_uid[2];
        card_info->uid[3] = raw_uid[3];
        
        // Cập nhật trạng thái xác thực bằng logic nghiệp vụ
        card_info->is_authorized = CheckAuthorization(raw_uid);
        
        return RFID_APP_OK;
    }

    return RFID_APP_READ_ERROR;
}