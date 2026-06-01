# File: MCUBoot_Config.cmake
# This file provides a mechanism to configure MCUBoot macros via CMake variables.
# You can set these variables in the root CMakeLists.txt or via command line.
# Định nghĩa biến để xác định sử dụng thư viện mbedTLS hay không
set(USE_MBEDTLS         ON)
set(USE_TINYCRYPT       OFF)
set(USE_FIAT_CRYPTO     OFF)
set(USE_NRF_CRYPTO      OFF)
set(MCUBOOT_STRATEGY    "SWAP_SCRATCH")
set(MCUBOOT_SIGN_ALGO   "EC256")
# set(MCUBOOT_WATCHDOG_FEED_MACRO "mcuboot_watchdog_feed()")
# set(MCUBOOT_FIH_PROFILE "OFF")

# --- Helper Function to set definitions ---
macro(mcuboot_set_config VAR MACRO_NAME DEFAULT_VAL)
    if(NOT DEFINED ${VAR})
        set(${VAR} ${DEFAULT_VAL})
    endif()
    
    if(${VAR} STREQUAL "ON")
        target_compile_definitions(Lib_MCUBoot PUBLIC ${MACRO_NAME})
    elseif(${VAR} STREQUAL "OFF")
        # Do nothing or undefine if needed
    else()
        # Assume it's a value (like image count or alignment)
        target_compile_definitions(Lib_MCUBoot PUBLIC ${MACRO_NAME}=${${VAR}})
    endif()
endmacro()

# ─── Crypto Backend Selection ──────────────────────────────────────────────
if(USE_MBEDTLS STREQUAL "ON")
    target_compile_definitions(Lib_MCUBoot PUBLIC MCUBOOT_USE_MBED_TLS)
    target_compile_definitions(Lib_MCUBoot PUBLIC MBEDTLS_PLATFORM_C)
    target_compile_definitions(Lib_MCUBoot PUBLIC MBEDTLS_PLATFORM_MEMORY)
    target_compile_definitions(Lib_MCUBoot PUBLIC MBEDTLS_CONFIG_FILE=<mbedtls_config.h>)
elseif(USE_TINYCRYPT STREQUAL "ON")
    print_error_message("TINYCRYPT is not supported in this version of MCUBoot.")
    # target_compile_definitions(Lib_MCUBoot PUBLIC MCUBOOT_USE_TINYCRYPT)
    # target_compile_definitions(Lib_MCUBoot PUBLIC MCUBOOT_BUILTIN_KEY)
elseif(USE_PSA_CRYPTO STREQUAL "ON")
    print_error_message("PSA is not supported in this version of MCUBoot.")
    # target_compile_definitions(Lib_MCUBoot PUBLIC MCUBOOT_USE_PSA_CRYPTO)
endif()

# ─── Upgrade Strategy ──────────────────────────────────────────────────────
# Options: SWAP_SCRATCH, SWAP_MOVE, OVERWRITE_ONLY, DIRECT_XIP, RAM_LOAD
if(MCUBOOT_STRATEGY STREQUAL "SWAP_SCRATCH")
    target_compile_definitions(Lib_MCUBoot PUBLIC MCUBOOT_SWAP_USING_SCRATCH=1)
elseif(MCUBOOT_STRATEGY STREQUAL "SWAP_MOVE")
    target_compile_definitions(Lib_MCUBoot PUBLIC MCUBOOT_SWAP_USING_MOVE=1)
elseif(MCUBOOT_STRATEGY STREQUAL "OVERWRITE_ONLY")
    target_compile_definitions(Lib_MCUBoot PUBLIC MCUBOOT_OVERWRITE_ONLY=1)
endif()

# ─── Signature Algorithm ───────────────────────────────────────────────────
# Options: EC256, RSA2048, ED25519
if(MCUBOOT_SIGN_ALGO STREQUAL "EC256")
    target_compile_definitions(Lib_MCUBoot PUBLIC MCUBOOT_SIGN_EC256)
elseif(MCUBOOT_SIGN_ALGO STREQUAL "RSA2048")
    print_error_message("RSA2048 is not supported in this version of MCUBoot.")
    # target_compile_definitions(Lib_MCUBoot PUBLIC MCUBOOT_SIGN_RSA)
    # target_compile_definitions(Lib_MCUBoot PUBLIC MCUBOOT_SIGN_RSA_LEN=2048)
endif()

# ─── Image Layout & Flash ──────────────────────────────────────────────────
# mcuboot_set_config(MCUBOOT_IMAGE_NUMBER         MCUBOOT_IMAGE_NUMBER          1)
# mcuboot_set_config(MCUBOOT_BOOT_MAX_ALIGN       MCUBOOT_BOOT_MAX_ALIGN        8)
# mcuboot_set_config(MCUBOOT_MAX_IMG_SECTORS      MCUBOOT_MAX_IMG_SECTORS       128)
# mcuboot_set_config(MCUBOOT_USE_FLASH_AREA_GET_SECTORS MCUBOOT_USE_FLASH_AREA_GET_SECTORS ON)

# ─── Logging Configuration ─────────────────────────────────────────────────
# mcuboot_set_config(MCUBOOT_LOGGING_ENABLE       MCUBOOT_HAVE_LOGGING          ON)
# Level: 0=OFF, 1=ERR, 2=WRN, 3=INF, 4=DBG
# mcuboot_set_config(MCUBOOT_LOG_LEVEL            MCUBOOT_LOG_LEVEL             3)

# ─── Assertion Configuration (mcuboot_assert.h) ────────────────────────────
# mcuboot_set_config(MCUBOOT_ASSERT_ENABLE        MCUBOOT_HAVE_ASSERT_H         ON)

# ─── Watchdog Configuration ────────────────────────────────────────────────
# if(NOT DEFINED MCUBOOT_WATCHDOG_FEED_MACRO)
#     set(MCUBOOT_WATCHDOG_FEED_MACRO "mcuboot_watchdog_feed()")
# endif()
# target_compile_definitions(Lib_MCUBoot PUBLIC "MCUBOOT_WATCHDOG_FEED()=${MCUBOOT_WATCHDOG_FEED_MACRO}")

# ─── Fault Injection Hardening ─────────────────────────────────────────────
# if(NOT DEFINED MCUBOOT_FIH_PROFILE)
#     set(MCUBOOT_FIH_PROFILE "OFF")
# endif()
# target_compile_definitions(Lib_MCUBoot PUBLIC MCUBOOT_FIH_PROFILE_${MCUBOOT_FIH_PROFILE})
