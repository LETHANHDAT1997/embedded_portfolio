/**
 * @file radio_module.h
 * @brief Lớp trung gian quản lý chức năng truyền/nhận dữ liệu RF 2.4GHz
 */
#ifndef RADIO_MODULE_H
#define RADIO_MODULE_H

#include <stdint.h>
#include <stdbool.h>

/* Kích thước payload mặc định (phải khớp với NRF24L01P_DEFAULT_STATIC_PAYLOAD_BYTES) */
#define RADIO_PAYLOAD_MAX_SIZE      32
#define RADIO_PAYLOAD_DEFAULT_SIZE  8
#define RADIO_ADDRESS_MAX_LENGTH    5

/* Định nghĩa các mã lỗi ở mức độ ứng dụng (dễ hiểu hơn) */
typedef enum {
    RADIO_APP_OK = 0,           ///< Thành công
    RADIO_APP_INIT_ERROR,       ///< Lỗi khởi tạo module
    RADIO_APP_SEND_ERROR,       ///< Lỗi gửi dữ liệu
    RADIO_APP_RECEIVE_ERROR,    ///< Lỗi nhận dữ liệu
    RADIO_APP_NO_DATA,          ///< Không có dữ liệu trong FIFO
    RADIO_APP_INVALID_PARAM,    ///< Tham số không hợp lệ
    RADIO_APP_TIMEOUT           ///< Hết thời gian chờ
} Radio_Status_t;

/* Chế độ hoạt động của module */
typedef enum {
    RADIO_MODE_TX = 0,          ///< Chế độ phát
    RADIO_MODE_RX               ///< Chế độ thu
} Radio_Mode_t;

/* Cấu trúc lưu trữ dữ liệu nhận được trả về cho Application */
typedef struct {
    uint8_t data[RADIO_PAYLOAD_MAX_SIZE];
    uint8_t length;
    bool    is_valid;           ///< Dữ liệu hợp lệ hay không
} Radio_Packet_t;

/* Kiểu callback khi nhận được dữ liệu qua IRQ */
typedef void (*Radio_RxCallback_t)(const Radio_Packet_t *packet);

/* Các hàm API giao tiếp với Application */
Radio_Status_t Radio_Service_Init(Radio_Mode_t mode);
Radio_Status_t Radio_Service_Deinit(void);
Radio_Status_t Radio_Service_Send(const uint8_t *data, uint8_t length);
Radio_Status_t Radio_Service_Receive(Radio_Packet_t *packet);
Radio_Status_t Radio_Service_RegisterCallback(Radio_RxCallback_t callback);

#endif /* RADIO_MODULE_H */
