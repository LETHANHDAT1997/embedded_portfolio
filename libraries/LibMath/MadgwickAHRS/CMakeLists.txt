# 📚 Tạo thư viện tĩnh cho thuật toán Kalman Filter
add_library(MadgwickAHRS STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/MadgwickAHRS.c
)

# Cung cấp đường dẫn include công khai
# để các target khác có thể #include "MadgwickAHRS.h"
target_include_directories(MadgwickAHRS
    PUBLIC 
    ${CMAKE_SOURCE_DIR}/libraries/Inc
    ${CMAKE_CURRENT_SOURCE_DIR}/inc
)

# Liên kết thư viện toán học chuẩn
# để sử dụng các hàm toán học như sqrtf, sinf, cosf, v.v.
target_link_libraries(MadgwickAHRS PRIVATE m)
