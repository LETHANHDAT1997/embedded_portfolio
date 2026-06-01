# Tạo thư viện STATIC tên là LibRingBuffer
add_library(LibRingBuffer STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ring_buffer.c
)

# Cung cấp đường dẫn include cho các target khác sử dụng LibRingBuffer
target_include_directories(LibRingBuffer
    PUBLIC 
    ${CMAKE_SOURCE_DIR}/libraries/Inc
    ${CMAKE_CURRENT_SOURCE_DIR}/inc
)