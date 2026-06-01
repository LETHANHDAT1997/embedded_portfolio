# Include build_config.cmake file
include("enviroment/cmake_config/build_config.cmake")

# Định nghĩa tên của project
# set(PROJECT_NAME "MyCProject")

# ------------------------------------------------------------ Cấu hình phụ thuộc cho layer Application ------------------------------------------------------------ #
# set(LIB_APPLICATION_NAME    "Lib_Application")                  # Tên của thư viện nhóm "Lib_Application"
# set(LIB_APPLICATION_DIR     "${CMAKE_SOURCE_DIR}/application")
# Kiểm tra nếu đang dùng ứng dụng BootLoader_Test hoặc BootLoader_TinyCrypt_Test để định nghĩa tiền xử lý tương ứng
if(USE_APPLICATION STREQUAL "BootLoader_Test" OR USE_APPLICATION STREQUAL "BootLoader_TinyCrypt_Test")
    add_definitions(-DUSE_BOOTLOADER)
endif()
# ############################################################################################################################################# #

# ------------------------------------------------------------ Cấu hình phụ thuộc cho layer Platform ------------------------------------------------------------ #
# set(LIB_PLATFORM_NAME   "Lib_Platform")     # Tên của thư viện nhóm "Lib_Platform"
# set(LIB_PLATFORM_DIR    "${CMAKE_SOURCE_DIR}/platform")
# set(USE_FREERTOS        ON)                # Định nghĩa cho biết bạn đang sử dụng FreeRTOS hay không, nếu ON thì đang sử dụng FreeRTOS, nếu OFF thì không sử dụng FreeRTOS
# set(PLATFORM_DRIVER     "USE_HAL_DRIVER")   # Định nghĩa loại driver sử dụng
# set(MCU_FAMILY          "STM32F446xx")      # Định nghĩa họ vi điều khiển STM32
# Kiểm tra biến USE_FREERTOS
if(USE_FREERTOS STREQUAL "ON")
    add_definitions(-DUSE_FREERTOS)
endif()
# Kiểm tra loại driver sử dụng
if(${PLATFORM_DRIVER} STREQUAL "USE_HAL_DRIVER")
    add_definitions(-DUSE_HAL_DRIVER)
elseif(${PLATFORM_DRIVER} STREQUAL "USE_LL_DRIVER")
    add_definitions(-DUSE_LL_DRIVER)
else()
    print_error_message("Invalid PLATFORM_DRIVER value: ${PLATFORM_DRIVER}. Valid values are USE_HAL_DRIVER or USE_LL_DRIVER.")
endif()
# Kiểm tra họ vi điều khiển STM32
if(${MCU_FAMILY} STREQUAL "STM32F446xx")
    add_definitions(-DSTM32F446xx)
else()
    print_error_message("Invalid MCU_FAMILY value: ${MCU_FAMILY}. Valid values are STM32F446xx or STM32L476xx.")
endif()
# ############################################################################################################################################# #

# ------------------------------------------------------------ Cấu hình phụ thuộc cho layer System Startup ------------------------------------------------------------ #
set(LIB_SYSTEM_STARTUP_NAME "Lib_System_Startup")                   # Tên của thư viện nhóm "Lib_System_Startup"
set(LIB_SYSTEM_STARTUP_DIR  "${CMAKE_SOURCE_DIR}/system_startup")
set(USE_SERIAL_LOG          ON)                                     # Định nghĩa biến để bật hoặc tắt việc sử dụng Serial Log trong toàn bộ dự án
# Kiểm tra biến USE_SERIAL_LOG
if(USE_SERIAL_LOG STREQUAL "ON")
    add_definitions(-DSERIAL_LOG)
endif()
# ############################################################################################################################################# #

# ------------------------------------------------------------ Cấu hình phụ thuộc cho layer Devices ------------------------------------------------------------ #
# set(LIB_DEVICES_NAME   "Lib_Devices")               # Tên của thư viện nhóm "Lib_Devices"
# set(LIB_DEVICES_DIR    "${CMAKE_SOURCE_DIR}/devices")
# set(USE_DHT22          ON)
# set(USE_HMC5883L       ON)
# set(USE_MPU6050        ON)
# set(USE_QMC5883L       ON)
# set(USE_RC522          ON)
# set(USE_RF24L01        ON)
if(USE_DHT22 STREQUAL "ON")
    add_definitions(-DUSE_DHT22)
endif()
if(USE_HMC5883L STREQUAL "ON")
    add_definitions(-DUSE_HMC5883L)
endif()
if(USE_MPU6050 STREQUAL "ON")
    add_definitions(-DUSE_MPU6050)
endif()
if(USE_QMC5883L STREQUAL "ON")
    add_definitions(-DUSE_QMC5883L)
endif()
if(USE_RC522 STREQUAL "ON")
    add_definitions(-DUSE_RC522)
endif()
if(USE_RF24L01 STREQUAL "ON")
    add_definitions(-DUSE_RF24L01)
endif()
if(USE_SDCARD_DEV STREQUAL "ON")
    add_definitions(-DUSE_SDCARD_DEV)
endif()
if(USE_USB_HOST_DEV STREQUAL "ON")
    add_definitions(-DUSE_USB_HOST_DEV)
endif()

# ############################################################################################################################################################### #

# ------------------------------------------------------------ Cấu hình phụ thuộc cho layer Middlewares ------------------------------------------------------------ #
# set(LIB_MIDDLEWARES_NAME "Lib_Middleware")                  # Tên của thư viện nhóm "Lib_Middleware"
# set(LIB_MIDDLEWARES_DIR  "${CMAKE_SOURCE_DIR}/middlewares")
# set(USE_MCUBOOT    ON)                                      # Định nghĩa biến để bật hoặc tắt việc sử dụng MCUBoot trong toàn bộ dự án, nếu ON thì đang sử dụng MCUBoot, nếu OFF thì không sử dụng MCUBoot
# set(USE_TINYCRYPT  OFF)                                     # Định nghĩa biến để bật hoặc tắt việc sử dụng TinyCRYPT trong toàn bộ dự án, nếu ON thì đang sử dụng TinyCRYPT, nếu OFF thì không sử dụng TinyCRYPT
# set(USE_FATFS      ON)                                      # Định nghĩa biến để bật hoặc tắt việc sử dụng FatFs trong toàn bộ dự án, nếu ON thì đang sử dụng FatFs, nếu OFF thì không sử dụng FatFs
# set(USE_MICRORL    ON)                                      # Định nghĩa biến để bật hoặc tắt việc sử dụng Microrl trong toàn bộ dự án, nếu ON thì đang sử dụng Microrl, nếu OFF thì không sử dụng Microrl  
# Kiểm tra biến USE_MCUBOOT
if(USE_MCUBOOT STREQUAL "ON")
    add_definitions(-DUSE_MCUBOOT)
endif()
# Kiểm tra biến USE_TINYCRYPT
if(USE_TINYCRYPT STREQUAL "ON")
    add_definitions(-DUSE_TINYCRYPT)
endif()
if(USE_FATFS STREQUAL "ON")
    add_definitions(-DUSE_FATFS)
endif()
if(USE_MICRORL STREQUAL "ON")
    add_definitions(-DUSE_MICRORL)
endif()
# ############################################################################################################################################# #

# ------------------------------------------------------------ Cấu hình phụ thuộc cho layer Services ------------------------------------------------------------ #
# set(LIB_SERVICES_NAME       "Lib_Services")                   # Tên của thư viện nhóm "Lib_Services"
# set(LIB_SERVICES_DIR        "${CMAKE_SOURCE_DIR}/services")
# set(USE_ORIENTATION_SENSOR  ON)                               # Định nghĩa biến để bật hoặc tắt việc sử dụng orientation sensor trong toàn bộ dự án, nếu ON thì đang sử dụng orientation sensor, nếu OFF thì không sử dụng orientation sensor
# set(USE_RADIO               OFF)                              # Định nghĩa biến để bật hoặc tắt việc sử dụng radio trong toàn bộ dự án, nếu ON thì đang sử dụng radio, nếu OFF thì không sử dụng radio
# set(USE_RFID                ON)                               # Định nghĩa biến để bật hoặc tắt việc sử dụng RFID RC522 trong toàn bộ dự án, nếu ON thì đang sử dụng RFID RC522, nếu OFF thì không sử dụng RFID RC522
# set(USE_SD_CARD             ON)                               # Định nghĩa biến để bật hoặc tắt việc sử dụng SDCARD driver trong toàn bộ dự án, nếu ON thì đang sử dụng SDCARD driver, nếu OFF thì không sử dụng SDCARD driver
# set(USE_USB_DRIVE           ON)                               # Định nghĩa biến để bật hoặc tắt việc sử dụng USB driver trong toàn bộ dự án, nếu ON thì đang sử dụng USB driver, nếu OFF thì không sử dụng USB driver
if(USE_ORIENTATION_SENSOR STREQUAL "ON")
    add_definitions(-DUSE_ORIENTATION_SENSOR)
endif()
if(USE_RADIO STREQUAL "ON")
    add_definitions(-DUSE_RADIO)
endif()
if(USE_RFID STREQUAL "ON")
    add_definitions(-DUSE_RFID)
endif()
if(USE_SD_CARD STREQUAL "ON")
    add_definitions(-DUSE_SD_CARD)
endif()
if(USE_USB_DRIVE STREQUAL "ON")
    add_definitions(-DUSE_USB_DRIVE)
endif()
if(USE_SHA256_ECDSA_P256_AES_128_CCM STREQUAL "ON")
    add_definitions(-DUSE_SHA256_ECDSA_P256_AES_128_CCM)
endif()
# ############################################################################################################################################################### #

# ------------------------------------------------------------ Cấu hình phụ thuộc cho layer Libraries ------------------------------------------------------------ #
# set(LIB_LIBRARIES_NAME "Lib_Libraries") # Tên của thư viện nhóm "Lib_Libraries"
# set(LIB_LIBRARIES_DIR  "${CMAKE_SOURCE_DIR}/libraries")
# # Thư mục Lib_Math
# set(USE_KALMAN_FILTER       ON)  # Định nghĩa biến để bật hoặc tắt việc sử dụng kalman filter trong toàn bộ dự án, nếu ON thì đang sử dụng kalman filter, nếu OFF thì không sử dụng kalman filter
# set(USE_MADGWICK_FILTER     ON)  # Định nghĩa biến để bật hoặc tắt việc sử dụng madgwick filter trong toàn bộ dự án, nếu ON thì đang sử dụng madgwick filter, nếu OFF thì không sử dụng madgwick filter
# set(USE_PID                 ON)  # Định nghĩa biến để bật hoặc tắt việc sử dụng pid filter trong toàn bộ dự án, nếu ON thì đang sử dụng pid filter, nếu OFF thì không sử dụng pid filter
# set(USE_MATH_ULTILITY       ON)  # Định nghĩa biến để bật hoặc tắt việc sử dụng math ultility trong toàn bộ dự án, nếu ON thì đang sử dụng math ultility, nếu OFF thì không sử dụng math ultility
# # Thư mục Lib_Utility
# set(USE_RING_BUFFER         ON)  # Định nghĩa biến để bật hoặc tắt việc sử dụng ring buffer trong toàn bộ dự án, nếu ON thì đang sử dụng ring buffer, nếu OFF thì không sử dụng ring buffer
# set(USE_ELAPSED_TIME       OFF)  # Định nghĩa biến để bật hoặc tắt việc sử dụng elapsed time trong toàn bộ dự án, nếu ON thì đang sử dụng elapsed time, nếu OFF thì không sử dụng elapsed time
if(USE_KALMAN_FILTER STREQUAL "ON")
    add_definitions(-DUSE_KALMAN_FILTER)
endif()
if(USE_MADGWICK_FILTER STREQUAL "ON")
    add_definitions(-DUSE_MADGWICK_FILTER)
endif()
if(USE_PID STREQUAL "ON")
    add_definitions(-DUSE_PID)
endif()
if(USE_MATH_ULTILITY STREQUAL "ON")
    add_definitions(-DUSE_MATH_ULTILITY)
endif()
if(USE_RING_BUFFER STREQUAL "ON")
    add_definitions(-DUSE_RING_BUFFER)
endif()
if(USE_ELAPSED_TIME STREQUAL "ON")
    add_definitions(-DUSE_ELAPSED_TIME)
endif()
# ############################################################################################################################################################### #

# ------------------------------------------------------------ Thêm tất cả các thư mục cần thiết cho dự án được chọn ------------------------------------------------------------ #
# Thêm các thư mục con và xử lí các cấu trúc CMakeList bên trong thư mục con đó, thường phải đi kèm với include_directories hoặc target_include_directories, nếu không các thư viện hoặc executable được tạo ra không để làm gì cả
set(ADD_SUBDIRECTORY)
if(USE_APPLICATION STREQUAL "BootLoader_Test")
    list(APPEND ADD_SUBDIRECTORY ${LIB_PLATFORM_DIR})
    list(APPEND ADD_SUBDIRECTORY ${LIB_SYSTEM_STARTUP_DIR})
    list(APPEND ADD_SUBDIRECTORY ${LIB_LIBRARIES_DIR})
    list(APPEND ADD_SUBDIRECTORY ${LIB_MIDDLEWARES_DIR})
    list(APPEND ADD_SUBDIRECTORY ${LIB_APPLICATION_DIR})
else()
    list(APPEND ADD_SUBDIRECTORY ${LIB_PLATFORM_DIR})
    list(APPEND ADD_SUBDIRECTORY ${LIB_DEVICES_DIR})
    list(APPEND ADD_SUBDIRECTORY ${LIB_LIBRARIES_DIR})
    list(APPEND ADD_SUBDIRECTORY ${LIB_MIDDLEWARES_DIR})
    list(APPEND ADD_SUBDIRECTORY ${LIB_SERVICES_DIR})
    list(APPEND ADD_SUBDIRECTORY ${LIB_SYSTEM_STARTUP_DIR})
    list(APPEND ADD_SUBDIRECTORY ${LIB_APPLICATION_DIR})
endif()
# ############################################################################################################################################################### #
