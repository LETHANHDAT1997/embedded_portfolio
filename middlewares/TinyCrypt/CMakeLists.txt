# Tạo thư viện cho TinyCrypt
add_library(
        Lib_TinyCrypt
        STATIC
        
        # --- TinyCrypt Sources ---
        ${CMAKE_CURRENT_SOURCE_DIR}/lib/source/aes_decrypt.c
        ${CMAKE_CURRENT_SOURCE_DIR}/lib/source/aes_encrypt.c
        ${CMAKE_CURRENT_SOURCE_DIR}/lib/source/cbc_mode.c
        ${CMAKE_CURRENT_SOURCE_DIR}/lib/source/ccm_mode.c
        ${CMAKE_CURRENT_SOURCE_DIR}/lib/source/cmac_mode.c
        ${CMAKE_CURRENT_SOURCE_DIR}/lib/source/ctr_mode.c
        ${CMAKE_CURRENT_SOURCE_DIR}/lib/source/ctr_prng.c
        ${CMAKE_CURRENT_SOURCE_DIR}/lib/source/ecc.c
        ${CMAKE_CURRENT_SOURCE_DIR}/lib/source/ecc_dh.c
        ${CMAKE_CURRENT_SOURCE_DIR}/lib/source/ecc_dsa.c
        ${CMAKE_CURRENT_SOURCE_DIR}/lib/source/ecc_platform_specific.c
        ${CMAKE_CURRENT_SOURCE_DIR}/lib/source/hmac.c
        ${CMAKE_CURRENT_SOURCE_DIR}/lib/source/hmac_prng.c
        ${CMAKE_CURRENT_SOURCE_DIR}/lib/source/sha256.c
        ${CMAKE_CURRENT_SOURCE_DIR}/lib/source/sha512.c
        ${CMAKE_CURRENT_SOURCE_DIR}/lib/source/utils.c
)

# Thêm các thư mục header cần thiết vào thư viện Lib_TinyCrypt
target_include_directories(
    Lib_TinyCrypt 
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/lib/include
)

# Liên kết với các thư viện hệ thống nếu cần (TinyCrypt thường độc lập)
target_link_libraries(Lib_TinyCrypt
    PUBLIC
    Lib_Platform
)

# Các tùy chọn biên dịch để bỏ qua một số cảnh báo từ mã nguồn thư viện
target_compile_options(Lib_TinyCrypt PRIVATE
    -Wno-unused-parameter
    -Wno-missing-field-initializers
    -Wno-sign-compare
)
