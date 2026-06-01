add_library(RC522 STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/rc522.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/rc522_wrapper.c
)

target_include_directories(RC522 PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/inc
)

# Nếu driver này cần các thư viện chung (ví dụ: Lib_Libraries), hãy thêm vào đây
target_link_libraries(RC522 PRIVATE Lib_Platform Lib_System_Startup)
