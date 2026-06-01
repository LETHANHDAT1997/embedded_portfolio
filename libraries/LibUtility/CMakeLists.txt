# Tạo một thư viện OBJECT để nhóm tất cả các module toán học.
# Thư viện này không được biên dịch, chỉ dùng để gom nhóm phụ thuộc.
add_library(Lib_Utilities INTERFACE)

# Thêm thư mục hiện tại vào đường dẫn include của Lib_Utilities.
# Điều này giúp các module khác có thể #include "define_macro_time.h".
# target_include_directories(Lib_Utilities
#     PUBLIC ${CMAKE_SOURCE_DIR}/libraries/Inc
# )

# Thêm các thư mục con chứa các thuật toán
if(USE_ELAPSED_TIME STREQUAL "ON")
    add_subdirectory(calculate_Elapsed_Time)
    # Liên kết tất cả các thư viện thuật toán con vào thư viện nhóm "Lib_Utilities".
    target_link_libraries(Lib_Utilities INTERFACE LibElapsedTimeCalculate)
endif()

if(USE_RING_BUFFER STREQUAL "ON")
    add_subdirectory(ring_buffer)
    # Liên kết tất cả các thư viện thuật toán con vào thư viện nhóm "Lib_Utilities".
    target_link_libraries(Lib_Utilities INTERFACE LibRingBuffer)
endif()
