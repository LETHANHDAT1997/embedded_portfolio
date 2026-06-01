add_library(RF24L01 STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/RF24L01.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/RF24L01_Wrapper.c
)

target_include_directories(RF24L01 PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/inc
)

# Nếu driver này cần các thư viện chung (ví dụ: Lib_Libraries), hãy thêm vào đây
target_link_libraries(RF24L01 PRIVATE Lib_Platform)