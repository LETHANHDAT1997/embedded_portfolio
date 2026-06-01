# Tạo thư viện bằng các mã nguồn bên trong thư mục Drivers
add_library(${LIB_MIDDLEWARES_NAME} INTERFACE)

target_include_directories(${LIB_MIDDLEWARES_NAME} INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/Inc
)

# Thêm các thư mục con chứa các thuật toán
if(USE_FATFS STREQUAL "ON")
    add_subdirectory(FatFs)
    # Liên kết tất cả các thư viện thuật toán con vào thư viện nhóm "Lib_Middleware".
    target_link_libraries(${LIB_MIDDLEWARES_NAME} INTERFACE Lib_FatFS)
endif()

if(USE_MICRORL STREQUAL "ON")
    add_subdirectory(Microrl)
    # Liên kết tất cả các thư viện thuật toán con vào thư viện nhóm "Lib_Middleware".
    target_link_libraries(${LIB_MIDDLEWARES_NAME} INTERFACE Lib_Microrl)
endif()

if(USE_MCUBOOT STREQUAL "ON")
    add_subdirectory(MCUBoot)
    # Liên kết tất cả các thư viện thuật toán con vào thư viện nhóm "Lib_Middleware".
    target_link_libraries(${LIB_MIDDLEWARES_NAME} INTERFACE Lib_MCUBoot)
endif()

if(USE_TINYCRYPT STREQUAL "ON")
    add_subdirectory(TinyCrypt)
    # Liên kết tất cả các thư viện thuật toán con vào thư viện nhóm "Lib_Middleware".
    target_link_libraries(${LIB_MIDDLEWARES_NAME} INTERFACE Lib_TinyCrypt)
endif()
