# Tạo thư viện bằng các mã nguồn bên trong thư mục Core
add_library(${LIB_LIBRARIES_NAME} INTERFACE)

# Thêm các thư mục con chứa driver
add_subdirectory(LibMath)
add_subdirectory(LibUtility)

# Thêm các thư mục header cần thiết vào thư viện Lib_Drivers
target_link_libraries(${LIB_LIBRARIES_NAME} 
    INTERFACE 
    Lib_Algorithms
    Lib_Utilities
)
