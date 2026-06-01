# 📚 Tạo thư viện tĩnh cho thuật toán PID
add_library(PID_Algorithms STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/PID_Algorithms.c
)

# Cung cấp đường dẫn include công khai
# để các target khác có thể #include "PID_Algorithms.h"
target_include_directories(PID_Algorithms
    PUBLIC 
    ${CMAKE_SOURCE_DIR}/libraries/Inc
    ${CMAKE_CURRENT_SOURCE_DIR}/inc
)

# Liên kết thư viện toán học chuẩn
# để sử dụng các hàm toán học như sqrtf, sinf, cosf, v.v.
target_link_libraries(PID_Algorithms PRIVATE m)
