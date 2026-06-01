# Tạo thư viện bằng các mã nguồn bên trong thư mục MCUBoot
add_library(
        Lib_MCUBoot
        STATIC
        
        # --- STM32 Porting Sources ---
        ${CMAKE_CURRENT_SOURCE_DIR}/STM32_Porting/src/app_dfu.c
        ${CMAKE_CURRENT_SOURCE_DIR}/STM32_Porting/src/crypto_backend.c
        ${CMAKE_CURRENT_SOURCE_DIR}/STM32_Porting/src/flash_map_backend.c
        ${CMAKE_CURRENT_SOURCE_DIR}/STM32_Porting/src/os_abstraction.c
        
        # --- Bootutil Sources ---
        ${CMAKE_CURRENT_SOURCE_DIR}/boot/bootutil/src/bootutil_area.c
        ${CMAKE_CURRENT_SOURCE_DIR}/boot/bootutil/src/bootutil_find_key.c
        ${CMAKE_CURRENT_SOURCE_DIR}/boot/bootutil/src/bootutil_img_hash.c
        ${CMAKE_CURRENT_SOURCE_DIR}/boot/bootutil/src/bootutil_img_security_cnt.c
        ${CMAKE_CURRENT_SOURCE_DIR}/boot/bootutil/src/bootutil_loader.c
        ${CMAKE_CURRENT_SOURCE_DIR}/boot/bootutil/src/bootutil_misc.c
        ${CMAKE_CURRENT_SOURCE_DIR}/boot/bootutil/src/bootutil_public.c
        ${CMAKE_CURRENT_SOURCE_DIR}/boot/bootutil/src/image_validate.c
        ${CMAKE_CURRENT_SOURCE_DIR}/boot/bootutil/src/image_ecdsa.c
        ${CMAKE_CURRENT_SOURCE_DIR}/boot/bootutil/src/loader.c
        ${CMAKE_CURRENT_SOURCE_DIR}/boot/bootutil/src/caps.c
        ${CMAKE_CURRENT_SOURCE_DIR}/boot/bootutil/src/tlv.c
        ${CMAKE_CURRENT_SOURCE_DIR}/boot/bootutil/src/fault_injection_hardening.c
        ${CMAKE_CURRENT_SOURCE_DIR}/boot/bootutil/src/fault_injection_hardening_delay_rng_mbedtls.c
        ${CMAKE_CURRENT_SOURCE_DIR}/boot/bootutil/src/swap_misc.c
        ${CMAKE_CURRENT_SOURCE_DIR}/boot/bootutil/src/swap_scratch.c
        ${CMAKE_CURRENT_SOURCE_DIR}/boot/bootutil/src/encrypted.c

)

# Include init file
include("${CMAKE_CURRENT_SOURCE_DIR}/mcuboot_config/MCUBoot_Config.cmake")

# Nếu sử dụng MBEDTLS thì import các thư viện mbebtls vào
if(USE_MBEDTLS STREQUAL "ON")

    target_sources( Lib_MCUBoot  PRIVATE   
            # --- mbedTLS Sources ---
            ${CMAKE_CURRENT_SOURCE_DIR}/ext/mbedtls/library/aes.c
            ${CMAKE_CURRENT_SOURCE_DIR}/ext/mbedtls/library/asn1parse.c
            ${CMAKE_CURRENT_SOURCE_DIR}/ext/mbedtls/library/asn1write.c
            ${CMAKE_CURRENT_SOURCE_DIR}/ext/mbedtls/library/bignum.c
            ${CMAKE_CURRENT_SOURCE_DIR}/ext/mbedtls/library/bignum_core.c
            ${CMAKE_CURRENT_SOURCE_DIR}/ext/mbedtls/library/constant_time.c
            ${CMAKE_CURRENT_SOURCE_DIR}/ext/mbedtls/library/ecdsa.c
            ${CMAKE_CURRENT_SOURCE_DIR}/ext/mbedtls/library/ecp.c
            ${CMAKE_CURRENT_SOURCE_DIR}/ext/mbedtls/library/ecp_curves.c
            ${CMAKE_CURRENT_SOURCE_DIR}/ext/mbedtls/library/error.c
            ${CMAKE_CURRENT_SOURCE_DIR}/ext/mbedtls/library/md.c
            ${CMAKE_CURRENT_SOURCE_DIR}/ext/mbedtls/library/oid.c
            ${CMAKE_CURRENT_SOURCE_DIR}/ext/mbedtls/library/pk.c
            ${CMAKE_CURRENT_SOURCE_DIR}/ext/mbedtls/library/pkparse.c
            ${CMAKE_CURRENT_SOURCE_DIR}/ext/mbedtls/library/platform.c
            ${CMAKE_CURRENT_SOURCE_DIR}/ext/mbedtls/library/platform_util.c
            ${CMAKE_CURRENT_SOURCE_DIR}/ext/mbedtls/library/sha256.c
    )

    # Thêm các thư mục header cần thiết vào thư viện Lib_MCUBoot
    target_include_directories(
        Lib_MCUBoot 
        PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/STM32_Porting/inc
        ${CMAKE_CURRENT_SOURCE_DIR}/boot/bootutil/include
        ${CMAKE_CURRENT_SOURCE_DIR}/boot/bootutil/src
        ${CMAKE_CURRENT_SOURCE_DIR}/ext/mbedtls/include
    )
endif()

# Nếu sư dụng tinycrypt thì import vào
if(USE_TINYCRYPT STREQUAL "ON")
    print_error_message("TINYCRYPT not support")
    # target_sources( Lib_MCUBoot  PRIVATE   
    #         # --- TinyCrypt Sources ---
    #         ${CMAKE_CURRENT_SOURCE_DIR}/ext/tinycrypt/lib/source/utils.c
    #         ${CMAKE_CURRENT_SOURCE_DIR}/ext/tinycrypt/lib/source/sha256.c
    #         ${CMAKE_CURRENT_SOURCE_DIR}/ext/tinycrypt/lib/source/ecc.c
    #         ${CMAKE_CURRENT_SOURCE_DIR}/ext/tinycrypt/lib/source/ecc_dsa.c
    #         # (Optional) If encryption is needed:
    #         ${CMAKE_CURRENT_SOURCE_DIR}/ext/tinycrypt/lib/source/aes_encrypt.c
    #         ${CMAKE_CURRENT_SOURCE_DIR}/ext/tinycrypt/lib/source/ctr_mode.c
    # )

    # # Thêm các thư mục header cần thiết vào thư viện Lib_MCUBoot
    # target_include_directories(Lib_MCUBoot PUBLIC
    #     ${CMAKE_CURRENT_SOURCE_DIR}/STM32_Porting/inc
    #     ${CMAKE_CURRENT_SOURCE_DIR}/boot/bootutil/include
    #     ${CMAKE_CURRENT_SOURCE_DIR}/boot/bootutil/src
    #     ${CMAKE_CURRENT_SOURCE_DIR}/ext/tinycrypt/lib/include
    # )
endif()

# Liên kết tất cả các thư viện thuật toán con vào thư viện nhóm "Lib_MCUBoot".
# Bất kỳ target nào liên kết với "Lib_MCUBoot" sẽ nhận được tất cả các module này.
target_link_libraries(Lib_MCUBoot
    PUBLIC
    Lib_Platform
    Lib_System_Startup
)

# Các config macro cho MCUBoot và mbedtls
# Use angle-bracket style for MBEDTLS_CONFIG_FILE so that the compiler
# searches -I directories (STM32_Porting/inc) instead of the bundled
# ext/mbedtls/include/mbedtls/ directory.
# target_compile_definitions(Lib_MCUBoot 
#     PUBLIC 
#     MBEDTLS_CONFIG_FILE=<mbedtls_config.h>
# )

# Relax strict warning flags for MCUBoot upstream sources:
# - MCUBoot's bootutil_misc.c uses assert() without <assert.h>
# - Logging macros produce unused __log_module_name variables
target_compile_options(Lib_MCUBoot PRIVATE
    -Wno-error=implicit-function-declaration
    -Wno-unused-variable
    -Wno-sign-conversion
    -Wno-sign-compare
    -Wno-conversion
    -include assert.h
)
