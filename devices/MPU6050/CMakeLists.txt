add_library(MPU6050 STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/mpu6050.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/mpu6050_Warpper.c
)

target_include_directories(MPU6050 PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/inc
)

# Nếu driver này cần các thư viện chung (ví dụ: Lib_Libraries), hãy thêm vào đây
target_link_libraries(MPU6050 PRIVATE Lib_Platform)
