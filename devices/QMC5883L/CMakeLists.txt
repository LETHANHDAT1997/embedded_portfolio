add_library(QMC5883L STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/qmc5883l.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/qmc5883l_Warpper.c
)

target_include_directories(QMC5883L PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/inc
)

# Nếu driver này cần các thư viện chung (ví dụ: Lib_Libraries), hãy thêm vào đây
target_link_libraries(QMC5883L PRIVATE Lib_Platform)
