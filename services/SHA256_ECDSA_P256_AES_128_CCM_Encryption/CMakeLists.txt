# Service: SHA256_ECDSA_P256_AES_128_CCM_Encryption
add_library(
        Lib_SHA256_ECDSA_P256_AES_128_CCM_Encryption
        STATIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src/SHA256_ECDSA_P256_AES_128_CCM_Encryption.c
)

# Thêm các thư mục header cần thiết
target_include_directories(
    Lib_SHA256_ECDSA_P256_AES_128_CCM_Encryption
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/inc
)

# Liên kết với TinyCrypt (cung cấp sha256, ecc, ecc_dsa)
target_link_libraries(Lib_SHA256_ECDSA_P256_AES_128_CCM_Encryption
    PUBLIC
    ${LIB_MIDDLEWARES_NAME}
    ${LIB_SYSTEM_STARTUP_NAME}
)
