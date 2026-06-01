# Đặt phiên bản tối thiểu của CMake yêu cầu
cmake_minimum_required(VERSION 3.22)



# Include init file
include("enviroment/cmake_config/cmake_init.cmake")
# Include project config file (phải đặt trước gcc-arm-none-eabi.cmake vì cần chọn linker script)
include("enviroment/cmake_config/project_config.cmake")
# Include config compiler file (phải đặt SAU USE_BOOTLOADER vì cần chọn linker script)
include("enviroment/cmake_config/gcc-arm-none-eabi.cmake")



# add_compile_definitions(USE_HAL_DRIVER STM32F446xx)




# Định nghĩa màu sắc in ra màn hình khi bắt đầu chạy CMake
print_complete_message("--------------------------------------------- CMAKE STARTED RUN ---------------------------------------------")



# Đặt tên cho project
project(${PROJECT_NAME})



# include_directories(${CMAKE_SOURCE_DIR}/services/USB_Drive/inc)

# Thêm các thư mục con
foreach(dir IN LISTS ADD_SUBDIRECTORY)
    add_subdirectory("${dir}")
endforeach()

# Thêm tệp nguồn vào file thực thi project
add_executable(${PROJECT_NAME})

# Cung cấp đường dẫn include công khai cho thư viện ${PROJECT_NAME}
add_bin_output(${PROJECT_NAME})

# Xuất thông tin kích thước file của target ${PROJECT_NAME}
print_size_infor_of_target(${PROJECT_NAME})

# Bật hỗ trợ in float trong printf (không cần cho bootloader)
if(NOT USE_APPLICATION STREQUAL "BootLoader_Test")
    target_link_options(${PROJECT_NAME} PRIVATE -u _printf_float)
endif()


# Liên kết các thư viện với target chính của dự án
if(USE_APPLICATION STREQUAL "BootLoader_Test")
    # Liên kết thư viện với target chính của dự án
    target_link_libraries(${PROJECT_NAME} PRIVATE -Wl,--whole-archive ${LIB_PLATFORM_NAME}       -Wl,--no-whole-archive)
    target_link_libraries(${PROJECT_NAME} PRIVATE -Wl,--whole-archive ${LIB_SYSTEM_STARTUP_NAME} -Wl,--no-whole-archive)
    target_link_libraries(${PROJECT_NAME} PRIVATE -Wl,--whole-archive ${LIB_MIDDLEWARES_NAME}    -Wl,--no-whole-archive)
    target_link_libraries(${PROJECT_NAME} PRIVATE -Wl,--whole-archive ${LIB_APPLICATION_NAME}    -Wl,--no-whole-archive)
else()
    target_link_libraries(${PROJECT_NAME} PRIVATE -Wl,--whole-archive ${LIB_PLATFORM_NAME}       -Wl,--no-whole-archive)
    target_link_libraries(${PROJECT_NAME} PRIVATE -Wl,--whole-archive ${LIB_SYSTEM_STARTUP_NAME} -Wl,--no-whole-archive)
    target_link_libraries(${PROJECT_NAME} PRIVATE -Wl,--whole-archive ${LIB_LIBRARIES_NAME}      -Wl,--no-whole-archive)
    target_link_libraries(${PROJECT_NAME} PRIVATE -Wl,--whole-archive ${LIB_DEVICES_NAME}        -Wl,--no-whole-archive)
    target_link_libraries(${PROJECT_NAME} PRIVATE -Wl,--whole-archive ${LIB_ALGORITHMS_NAME}     -Wl,--no-whole-archive)
    target_link_libraries(${PROJECT_NAME} PRIVATE -Wl,--whole-archive ${LIB_MIDDLEWARES_NAME}    -Wl,--no-whole-archive)
    target_link_libraries(${PROJECT_NAME} PRIVATE -Wl,--whole-archive ${LIB_SERVICES_NAME}       -Wl,--no-whole-archive)
    target_link_libraries(${PROJECT_NAME} PRIVATE -Wl,--whole-archive ${LIB_APPLICATION_NAME}    -Wl,--no-whole-archive)
endif()