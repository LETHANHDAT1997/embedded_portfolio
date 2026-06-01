# 📚 Tạo thư viện tĩnh cho các thuật toán tiện ích
add_library(Utility_Algorithms STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/Utility_Algorithms.c
)

# Cung cấp đường dẫn include công khai
# để các target khác có thể #include "Utility_Algorithms.h"
target_include_directories(Utility_Algorithms
    PUBLIC 
    ${CMAKE_SOURCE_DIR}/libraries/Inc
    ${CMAKE_CURRENT_SOURCE_DIR}/inc
)

# Liên kết thư viện toán học chuẩn
# để sử dụng các hàm toán học như sqrtf, sinf, cosf, v.v.
target_link_libraries(Utility_Algorithms PRIVATE m)