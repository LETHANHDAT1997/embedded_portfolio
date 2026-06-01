# Tạo một thư viện OBJECT để nhóm tất cả các module toán học.
# Thư viện này không được biên dịch, chỉ dùng để gom nhóm phụ thuộc.
add_library(Lib_Algorithms INTERFACE)

# Thêm thư mục hiện tại vào đường dẫn include của Lib_Algorithms.
# Điều này giúp các module khác có thể #include "define_macro_math.h".
# target_include_directories(Lib_Algorithms
#     PUBLIC ${CMAKE_SOURCE_DIR}/libraries/Inc
# )

# Thêm các thư mục con chứa các thuật toán
if(USE_KALMAN_FILTER STREQUAL "ON")
    add_subdirectory(Kalman_Filter_Algorithms)
    # Liên kết tất cả các thư viện thuật toán con vào thư viện nhóm "Lib_Algorithms".
    # Bất kỳ target nào liên kết với "Lib_Algorithms" sẽ nhận được tất cả các module này.
    target_link_libraries(Lib_Algorithms INTERFACE Kalman_Filter_Algorithms)
endif()

if(USE_PID STREQUAL "ON")
    add_subdirectory(PID_Algorithms)
    # Liên kết tất cả các thư viện thuật toán con vào thư viện nhóm "Lib_Algorithms".
    target_link_libraries(Lib_Algorithms INTERFACE PID_Algorithms)
endif()

if(USE_MADGWICK_FILTER STREQUAL "ON")
    add_subdirectory(MadgwickAHRS)
    # Liên kết tất cả các thư viện thuật toán con vào thư viện nhóm "Lib_Algorithms".
    target_link_libraries(Lib_Algorithms INTERFACE MadgwickAHRS)
endif()

if(USE_MATH_ULTILITY STREQUAL "ON")
    add_subdirectory(Utility_Algorithms)
    # Liên kết tất cả các thư viện thuật toán con vào thư viện nhóm "Lib_Algorithms".
    target_link_libraries(Lib_Algorithms INTERFACE Utility_Algorithms)
endif()


