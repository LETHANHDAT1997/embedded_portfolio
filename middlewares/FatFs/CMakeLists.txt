# Tạo thư viện bằng các mã nguồn bên trong thư mục Drivers
add_library(
        Lib_FatFS
        STATIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src/diskio.c
        ${CMAKE_CURRENT_SOURCE_DIR}/src/ff.c
        ${CMAKE_CURRENT_SOURCE_DIR}/src/ff_gen_drv.c
        ${CMAKE_CURRENT_SOURCE_DIR}/src/option/syscall.c
        ${CMAKE_CURRENT_SOURCE_DIR}/src/option/ccsbcs.c
)

# Thêm các thư mục header cần thiết vào thư viện Lib_Drivers
target_include_directories(
    Lib_FatFS 
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/inc
)

# Liên kết tất cả các thư viện thuật toán con vào thư viện nhóm "Lib_FatFS".
# Bất kỳ target nào liên kết với "Lib_FatFS" sẽ nhận được tất cả các module này.
target_link_libraries(Lib_FatFS
    PUBLIC
    Lib_Platform
)