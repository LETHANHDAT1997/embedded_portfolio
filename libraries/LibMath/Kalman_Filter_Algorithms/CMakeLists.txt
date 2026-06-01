# 📚 Tạo thư viện tĩnh cho thuật toán Kalman Filter
add_library(Kalman_Filter_Algorithms STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/Kalman_Filter_Algorithms.c
)

# Cung cấp đường dẫn include công khai
# để các target khác có thể #include "Kalman_Filter_Algorithms.h"
target_include_directories(Kalman_Filter_Algorithms
    PUBLIC 
    ${CMAKE_SOURCE_DIR}/libraries/Inc
    ${CMAKE_CURRENT_SOURCE_DIR}/inc
)