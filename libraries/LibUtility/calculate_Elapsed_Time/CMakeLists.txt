# Tạo thư viện OBJECT tên là LibElapsedTimeCalculate
add_library(LibElapsedTimeCalculate STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/calculate_Elapsed_Time.c
)

# Cung cấp đường dẫn include cho các target khác sử dụng LibElapsedTimeCalculate
target_include_directories(LibElapsedTimeCalculate
    PUBLIC 
    ${CMAKE_SOURCE_DIR}/libraries/Inc
    ${CMAKE_CURRENT_SOURCE_DIR}/inc
)