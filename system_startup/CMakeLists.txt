# Tạo thư viện bằng các mã nguồn bên trong thư mục Drivers
add_library(${LIB_SYSTEM_STARTUP_NAME} INTERFACE)

# Thêm các thư mục con chứa các thuật toán
add_subdirectory(Startup_Config)
add_subdirectory(System_Manager)

# Liên kết tất cả các thư viện thuật toán con vào thư viện nhóm "Lib_System_Startup".
# Bất kỳ target nào liên kết với "Lib_System_Startup" sẽ nhận được tất cả các module này.
target_link_libraries(${LIB_SYSTEM_STARTUP_NAME}
    INTERFACE
    Lib_Startup_Config
    Lib_System_Manager
)
