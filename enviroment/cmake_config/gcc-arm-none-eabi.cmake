# Include init file
include("enviroment/cmake_config/cmake_init.cmake")

# Thiết lập hệ thống và bộ vi xử lý mục tiêu
set(CMAKE_SYSTEM_NAME               Generic)           
set(CMAKE_SYSTEM_PROCESSOR          arm)                



# Cấu hình trình biên dịch và các thông số liên quan
set(CMAKE_C_COMPILER_FORCED     TRUE)                  
set(CMAKE_CXX_COMPILER_FORCED   TRUE)                   
set(CMAKE_C_COMPILER_ID         GNU)                    
set(CMAKE_CXX_COMPILER_ID       GNU)                    



# Xuất lệnh biên dịch để dễ dàng lập chỉ mục với các công cụ như clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)



# Chỉ định đường dẫn đến file Linker
print_infor_message("--------------------------------------------- LINKER SCRIPT CONFIG -------------------------------------------")
if(MCU_FAMILY STREQUAL "STM32F446xx")
    configure_file(
        "${CMAKE_SOURCE_DIR}/system_startup/Startup_Config/WeAct_STM32446/src/STM32F446XX_LINKER_SCRIPT.ld.in"
        "${CMAKE_BINARY_DIR}/STM32F446XX_LINKER_SCRIPT.ld"
        @ONLY
    )
    set(PATH_LINKER_FILE "${CMAKE_BINARY_DIR}/STM32F446XX_LINKER_SCRIPT.ld")
endif()



# Xác định phần mở rộng thực thi theo hệ điều hành (CMAKE_EXECUTABLE_SUFFIX chưa có tại thời điểm include)
if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Windows")
    set(TOOLCHAIN_SUFFIX ".exe")
else()
    set(TOOLCHAIN_SUFFIX "")
endif()

# Đặt các trình biên dịch cho C, C++, và các công cụ liên quan đến ARM
if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Linux")
    print_infor_message("--------------------------------------------- Run on Linux -------------------------------------------------")
    set(TOOLCHAIN_PREFIX "${CMAKE_SOURCE_DIR}/enviroment/Arm_GNU_Toolchain/arm-gnu-toolchain-15.2.rel1-x86_64-arm-none-eabi/bin/arm-none-eabi")
elseif(CMAKE_HOST_SYSTEM_NAME STREQUAL "Windows")
    print_infor_message("--------------------------------------------- Run on Windows ---------------------------------------------")
    set(TOOLCHAIN_PREFIX "${CMAKE_SOURCE_DIR}/enviroment/Arm_GNU_Toolchain/1331/bin/arm-none-eabi")
elseif(CMAKE_HOST_SYSTEM_NAME STREQUAL "Darwin")
    print_infor_message("--------------------------------------------- Run on macOS ---------------------------------------------")
else()
    print_infor_message("Other OS: ${CMAKE_HOST_SYSTEM_NAME}")
endif()

set(CMAKE_C_COMPILER                "${TOOLCHAIN_PREFIX}-gcc${TOOLCHAIN_SUFFIX}")
set(CMAKE_ASM_COMPILER              "${TOOLCHAIN_PREFIX}-gcc${TOOLCHAIN_SUFFIX}")
set(CMAKE_CXX_COMPILER              "${TOOLCHAIN_PREFIX}-g++${TOOLCHAIN_SUFFIX}")
set(CMAKE_LINKER                    "${TOOLCHAIN_PREFIX}-g++${TOOLCHAIN_SUFFIX}")
set(CMAKE_OBJCOPY                   "${TOOLCHAIN_PREFIX}-objcopy${TOOLCHAIN_SUFFIX}")
set(CMAKE_SIZE                      "${TOOLCHAIN_PREFIX}-size${TOOLCHAIN_SUFFIX}")



# Chỉ định tiêu chuẩn C là C11
set(CMAKE_C_STANDARD 11)     
# Bắt buộc sử dụng tiêu chuẩn C đã chỉ định         
set(CMAKE_C_STANDARD_REQUIRED ON)     
# Cho phép sử dụng các phần mở rộng của trình biên dịch nếu có (ví dụ GNU extensions)
set(CMAKE_C_EXTENSIONS ON)            



# Đặt tiêu chuẩn C++ thành C++17
set(CMAKE_CXX_STANDARD 17)           
# Bắt buộc sử dụng tiêu chuẩn C++ đã chỉ định  
set(CMAKE_CXX_STANDARD_REQUIRED ON)    
# Cho phép sử dụng các phần mở rộng của trình biên dịch nếu có
set(CMAKE_CXX_EXTENSIONS ON)           




# Đặt loại tệp thử nghiệm khi CMake kiểm tra khả năng biên dịch, thiết lập kiểu thử nghiệm là thư viện tĩnh
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

# Kích hoạt hỗ trợ cho các ngôn ngữ ASM, C và C++
enable_language(C CXX ASM)



# Thiết lập phần mở rộng của tệp thực thi cho từng loại ngôn ngữ
set(CMAKE_EXECUTABLE_SUFFIX_ASM     ".elf")  
set(CMAKE_EXECUTABLE_SUFFIX_C       ".elf")  
set(CMAKE_EXECUTABLE_SUFFIX_CXX     ".elf")

# MCU Configuration Map
if(MCU_FAMILY STREQUAL "STM32F446xx")
    set(MCU_CORE         "cortex-m4")
    set(MCU_FPU          "fpv4-sp-d16")
    set(MCU_FLOAT_ABI    "hard")
    set(MCU_ARCH_FLAGS   "")

elseif(MCU_FAMILY STREQUAL "STM32H563xx")
    set(MCU_CORE         "cortex-m33")
    set(MCU_FPU          "fpv5-sp-d16")
    set(MCU_FLOAT_ABI    "hard")
    set(MCU_ARCH_FLAGS   "-march=armv8-m.main+dsp+fp")

else()
    print_error_message("Unsupported MCU_FAMILY: ${MCU_FAMILY}")
endif()

# Tập hợp cờ MCU chung từ các biến đã cấu hình
set(MCU_FLAGS "-mcpu=${MCU_CORE} -mfpu=${MCU_FPU} -mfloat-abi=${MCU_FLOAT_ABI} ${MCU_ARCH_FLAGS}")



# ------------------------------------------------------------------------------------------ Cờ biên dịch cho C ------------------------------------------------------------------------------------------
# Cờ cho bộ vi xử lý cụ thể (MCU)
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} ${MCU_FLAGS}")
# Cờ cảnh báo và tối ưu hóa      
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wall -Wextra -Wpedantic -fdata-sections -ffunction-sections")
# Thêm cảnh báo nghiêm ngặt hơn cho C
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wconversion -Wsign-conversion -Wcast-align -Wnull-dereference -Wnonnull")
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wreturn-type -Wimplicit-function-declaration")
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Werror=return-type -Werror=implicit-function-declaration -Werror=implicit-int")
# set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} \
#         -Wshadow -Wpointer-arith \
#         -Wwrite-strings -Wlogical-op -Waggregate-return \
#         -Wfloat-equal -Wformat=2 \
#         -Wmissing-include-dirs -Wswitch-enum \
#         -Wredundant-decls -Wstrict-prototypes -Wmissing-prototypes \
#         -Wnested-externs -Winline \
#         -Werror=unused-variable \
#         -Werror=unused-parameter -Werror=sign-compare \
#         -Werror=nonnull -Werror=null-dereference \
#         -Werror"
#     )



# Kiểm tra nếu build type là Debug
if(CMAKE_BUILD_TYPE MATCHES Debug)
    # Debug, không tối ưu, thêm thông tin debug
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O0 -g3")  
    set(CMAKE_CXX_FLAGS_DEBUG          "-O0 -g3")
endif()



# Kiểm tra nếu build type là Release
if(CMAKE_BUILD_TYPE MATCHES Release)
    # Release, tối ưu không gian, không debug
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Os -g0")  
    set(CMAKE_CXX_FLAGS_RELEASE        "-Os -g0")
endif()



# ------------------------------------------------------------------------------------------ Cờ biên dịch cho ASM ------------------------------------------------------------------------------------------
set(CMAKE_ASM_FLAGS "${CMAKE_C_FLAGS} -x assembler-with-cpp -MMD -MP")         



# ------------------------------------------------------------------------------------------ Cờ biên dịch cho C++ ------------------------------------------------------------------------------------------
set(CMAKE_CXX_FLAGS "${CMAKE_C_FLAGS} -fno-rtti -fno-exceptions -fno-threadsafe-statics")
# Thêm cảnh báo nghiêm ngặt hơn cho C++ (bổ sung thêm ngoài các cờ kế thừa từ C)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wconversion -Wsign-conversion -Wcast-align -Wnull-dereference -Wnonnull -Werror=implicit-int")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wreturn-type")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Werror=return-type")
# set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} \
#         -Wshadow -Wpointer-arith \
#         -Wwrite-strings -Wlogical-op -Wuseless-cast \
#         -Wconversion -Wsign-conversion -Woverloaded-virtual \
#         -Wduplicated-cond -Wduplicated-branches \
#         -Wnull-dereference -Werror"
#     )



# ------------------------------------------------------------------------------------------ Cờ liên kết cho C ------------------------------------------------------------------------------------------
set(CMAKE_C_LINK_FLAGS "${MCU_FLAGS}")
set(CMAKE_C_LINK_FLAGS "${CMAKE_C_LINK_FLAGS} -T ${PATH_LINKER_FILE}")  
set(CMAKE_C_LINK_FLAGS "${CMAKE_C_LINK_FLAGS} --specs=nano.specs")   
set(CMAKE_C_LINK_FLAGS "${CMAKE_C_LINK_FLAGS} -Wl,-Map=${CMAKE_PROJECT_NAME}.map -Wl,--gc-sections")  
set(CMAKE_C_LINK_FLAGS "${CMAKE_C_LINK_FLAGS} -Wl,--start-group -lc -lm -Wl,--end-group")        
set(CMAKE_C_LINK_FLAGS "${CMAKE_C_LINK_FLAGS} -Wl,--print-memory-usage")               



# ------------------------------------------------------------------------------------------ Cờ liên kết cho C++ ------------------------------------------------------------------------------------------
set(CMAKE_CXX_LINK_FLAGS "${CMAKE_C_LINK_FLAGS} -Wl,--start-group -lstdc++ -lsupc++ -Wl,--end-group")

# ------------------------------------------------------------------------------------------ Cờ liên kết thư viện ------------------------------------------------------------------------------------------
set(TOOLCHAIN_LINK_LIBRARIES "m")

# add_compile_options(${CMAKE_C_LINK_FLAGS})
# add_compile_options(${CMAKE_CXX_LINK_FLAGS})
# add_compile_options(${CMAKE_ASM_FLAGS})
# add_link_options(${CMAKE_C_LINK_FLAGS})
# add_link_options(${CMAKE_CXX_LINK_FLAGS})
# add_link_options(${CMAKE_ASM_FLAGS})