add_library(DHT22 STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/dht22.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/dht22_Wrapper.c
)

target_include_directories(DHT22 PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/inc
)

# Nếu driver này cần các thư viện chung (ví dụ: Lib_Libraries), hãy thêm vào đây
target_link_libraries(DHT22 PRIVATE Lib_Platform)
