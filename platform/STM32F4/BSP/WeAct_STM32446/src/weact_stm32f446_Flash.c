/**
 ******************************************************************************
 * @file    weact_stm32f446_Flash.c
 * @brief   STM32F4 Flash BSP implementation
 *
 * Compile-time gating strategy
 * ----------------------------
 * HAL functions for PCROP, dual-boot OB, and RAM-resident clock control are
 * only declared in the HAL headers for specific sub-families.  To prevent
 * "undefined reference" linker errors those call sites must still be wrapped
 * in a compile-time guard.
 *
 * ALL such guards are collected in the single block below labelled
 * "§ Feature availability – one consolidated #if block".  No other #if chains
 * appear anywhere else in this file.  Every function body that needs a feature
 * test calls BSP_Flash_IsSupport_XXX() instead of repeating #if chains.
 ******************************************************************************
 */

#include "weact_stm32446.h"
#include <string.h>   /* memcpy */

/* =========================================================================
 * § Feature availability – ONE consolidated #if block
 *
 * Each internal macro maps to exactly one bool field in
 * BSP_Flash_FeatureFlags and is used only to initialise the pre-built
 * device descriptors below.  Function bodies never use these macros.
 * ========================================================================= */

#if defined(STM32F427xx) || defined(STM32F437xx) || defined(STM32F429xx) || \
    defined(STM32F439xx) || defined(STM32F469xx)  || defined(STM32F479xx)
#  define _BSP_FLASH_DUAL_BOOT_CAPABLE   1
#else
#  define _BSP_FLASH_DUAL_BOOT_CAPABLE   0
#endif

#if defined(STM32F427xx) || defined(STM32F437xx) || defined(STM32F429xx) || \
    defined(STM32F439xx) || defined(STM32F401xC) || defined(STM32F401xE) || \
    defined(STM32F410Tx) || defined(STM32F410Cx) || defined(STM32F410Rx) || \
    defined(STM32F411xE) || defined(STM32F446xx) || defined(STM32F469xx) || \
    defined(STM32F479xx) || defined(STM32F412Zx) || defined(STM32F412Vx) || \
    defined(STM32F412Rx) || defined(STM32F412Cx) || defined(STM32F413xx) || \
    defined(STM32F423xx)
#  define _BSP_FLASH_PCROP_CAPABLE       1
#else
#  define _BSP_FLASH_PCROP_CAPABLE       0
#endif

#if defined(STM32F410Tx) || defined(STM32F410Cx) || defined(STM32F410Rx) || \
    defined(STM32F411xE) || defined(STM32F446xx)  || defined(STM32F412Zx) || \
    defined(STM32F412Vx) || defined(STM32F412Rx)  || defined(STM32F412Cx)
#  define _BSP_FLASH_RAMFUNC_CAPABLE     1
#else
#  define _BSP_FLASH_RAMFUNC_CAPABLE     0
#endif

/* =========================================================================
 * § Device descriptor definitions
 *
 * Each BSP_Flash_SectorInfo table and the BSP_Flash_BankInfo array that
 * references it are declared static so the linker can discard descriptors
 * for devices not referenced by the application.
 *
 * Naming convention:
 *   s_sectors_<PART>_bank<N>[]    – sector table for bank N of <PART>
 *   s_banks_<PART>[]              – bank array for <PART>
 *   BSP_Flash_Device_<PART>       – public top-level descriptor
 * ========================================================================= */
#if defined(STM32F446xx)
/* -----------------------------------------------------------------
 * STM32F446xx
 *   - 512 KB single bank
 *   - 8 sectors (16/16/16/16/64/128/128/128 KB)
 *   - PCROP supported
 *   - RAM functions (StopFlashInterfaceClock etc.) supported
 *   - No dual-bank / no dual-boot
 * ----------------------------------------------------------------- */
static const BSP_Flash_SectorInfo s_sectors_F446_bank1[] =
{
    /*  halSectorId         baseAddress        sizeBytes  */
    { FLASH_SECTOR_0,  FLASH_BANK1_SECTOR_0_BASE,  16U * 1024U  },
    { FLASH_SECTOR_1,  FLASH_BANK1_SECTOR_1_BASE,  16U * 1024U  },
    { FLASH_SECTOR_2,  FLASH_BANK1_SECTOR_2_BASE,  16U * 1024U  },
    { FLASH_SECTOR_3,  FLASH_BANK1_SECTOR_3_BASE,  16U * 1024U  },
    { FLASH_SECTOR_4,  FLASH_BANK1_SECTOR_4_BASE,  64U * 1024U  },
    { FLASH_SECTOR_5,  FLASH_BANK1_SECTOR_5_BASE, 128U * 1024U  },
    { FLASH_SECTOR_6,  FLASH_BANK1_SECTOR_6_BASE, 128U * 1024U  },
    { FLASH_SECTOR_7,  FLASH_BANK1_SECTOR_7_BASE, 128U * 1024U  },
};

static const BSP_Flash_BankInfo s_banks_F446[] =
{
    {
        .halBankId   = FLASH_BANK_1,
        .baseAddress = FLASH_BANK1_SECTOR_0_BASE,
        .totalBytes  = FLASH_DEVICE_BANK1_SIZE,
        .numSectors  = FLASH_TOTAL_BANK1_SECTORS,
        .sectors     = s_sectors_F446_bank1,
    },
};

const BSP_Flash_DeviceInfo BSP_Flash_Device_STM32F446 =
{
    .name       = "STM32F446",
    .numBanks   = FLASH_TOTAL_BANKS,
    .totalBytes = FLASH_DEVICE_BANK1_SIZE,
    .banks      = s_banks_F446,
    .features   =
    {
        .dualBoot     = false,   /* no OB_DUAL_BOOT_ENABLE on F446 */
        .pcrop        = true,    /* HAL_FLASHEx_AdvOBProgram PCROP path present */
        .ramFunctions = true,    /* HAL_FLASHEx_StopFlashInterfaceClk present   */
    },
};

#elif defined(STM32F469xx)
/* -----------------------------------------------------------------
 * STM32F469xx
 *   - 2 MB dual bank  (Bank 1: sectors 0–11, Bank 2: sectors 12–23)
 *   - Each bank: 16/16/16/16/64/128/128/128/128/128/128/128 KB
 *   - PCROP supported
 *   - Dual-boot Option Byte supported
 *   - RAM functions NOT present on F469
 * ----------------------------------------------------------------- */
static const BSP_Flash_SectorInfo s_sectors_F469_bank1[] =
{
    { FLASH_SECTOR_0,  FLASH_SECTOR_0_BASE,  16U * 1024U  },
    { FLASH_SECTOR_1,  FLASH_SECTOR_1_BASE,  16U * 1024U  },
    { FLASH_SECTOR_2,  FLASH_SECTOR_2_BASE,  16U * 1024U  },
    { FLASH_SECTOR_3,  FLASH_SECTOR_3_BASE,  16U * 1024U  },
    { FLASH_SECTOR_4,  FLASH_SECTOR_4_BASE,  64U * 1024U  },
    { FLASH_SECTOR_5,  FLASH_SECTOR_5_BASE, 128U * 1024U  },
    { FLASH_SECTOR_6,  FLASH_SECTOR_6_BASE, 128U * 1024U  },
    { FLASH_SECTOR_7,  FLASH_SECTOR_7_BASE, 128U * 1024U  },
    { FLASH_SECTOR_8,  FLASH_SECTOR_8_BASE, 128U * 1024U  },
    { FLASH_SECTOR_9,  FLASH_SECTOR_9_BASE, 128U * 1024U  },
    { FLASH_SECTOR_10, FLASH_SECTOR_10_BASE, 128U * 1024U  },
    { FLASH_SECTOR_11, FLASH_SECTOR_11_BASE, 128U * 1024U  },
};

static const BSP_Flash_SectorInfo s_sectors_F469_bank2[] =
{
    { FLASH_SECTOR_12, FLASH_SECTOR_12_BASE,  16U * 1024U  },
    { FLASH_SECTOR_13, FLASH_SECTOR_13_BASE,  16U * 1024U  },
    { FLASH_SECTOR_14, FLASH_SECTOR_14_BASE,  16U * 1024U  },
    { FLASH_SECTOR_15, FLASH_SECTOR_15_BASE,  16U * 1024U  },
    { FLASH_SECTOR_16, FLASH_SECTOR_16_BASE,  64U * 1024U  },
    { FLASH_SECTOR_17, FLASH_SECTOR_17_BASE, 128U * 1024U  },
    { FLASH_SECTOR_18, FLASH_SECTOR_18_BASE, 128U * 1024U  },
    { FLASH_SECTOR_19, FLASH_SECTOR_19_BASE, 128U * 1024U  },
    { FLASH_SECTOR_20, FLASH_SECTOR_20_BASE, 128U * 1024U  },
    { FLASH_SECTOR_21, FLASH_SECTOR_21_BASE, 128U * 1024U  },
    { FLASH_SECTOR_22, FLASH_SECTOR_22_BASE, 128U * 1024U  },
    { FLASH_SECTOR_23, FLASH_SECTOR_23_BASE, 128U * 1024U  },
};

static const BSP_Flash_BankInfo s_banks_F469[] =
{
    {
        .halBankId   = FLASH_BANK_1,
        .baseAddress = FLASH_SECTOR_0_BASE,
        .totalBytes  = FLASH_DEVICE_BANK1_SIZE,
        .numSectors  = FLASH_TOTAL_BANK1_SECTORS,
        .sectors     = s_sectors_F469_bank1,
    },
    {
        .halBankId   = FLASH_BANK_2,
        .baseAddress = FLASH_SECTOR_12_BASE,
        .totalBytes  = FLASH_DEVICE_BANK2_SIZE,
        .numSectors  = FLASH_TOTAL_BANK2_SECTORS,
        .sectors     = s_sectors_F469_bank2,
    },
};

const BSP_Flash_DeviceInfo BSP_Flash_Device_STM32F469 =
{
    .name       = "STM32F469",
    .numBanks   = FLASH_TOTAL_BANKS,
    .totalBytes = (FLASH_DEVICE_BANK1_SIZE + FLASH_DEVICE_BANK2_SIZE),
    .banks      = s_banks_F469,
    .features   =
    {
        .dualBoot     = true,    /* OB_DUAL_BOOT_ENABLE bit present on F469 */
        .pcrop        = true,    /* dual-bank PCROP (SectorsBank1/Bank2)     */
        .ramFunctions = false,   /* HAL_FLASHEx_StopFlashInterfaceClk absent */
    },
};
#endif /* device selector */

/* =========================================================================
 * § Internal state
 * ========================================================================= */

static const BSP_Flash_DeviceInfo *s_pDevice = NULL;

/* =========================================================================
 * § Private helpers
 * ========================================================================= */

static inline BSP_Flash_Status prv_HalToStatus(HAL_StatusTypeDef h)
{
    switch (h)
    {
        case HAL_OK:      return BSP_FLASH_OK;
        case HAL_ERROR:   return BSP_FLASH_ERROR;
        case HAL_BUSY:    return BSP_FLASH_BUSY;
        case HAL_TIMEOUT: return BSP_FLASH_TIMEOUT;
        default:          return BSP_FLASH_ERROR;
    }
}

/** Clear all writable SR error flags before a new operation. */
static void prv_ClearErrorFlags(void)
{
    __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_EOP    | FLASH_FLAG_OPERR  |
                           FLASH_FLAG_WRPERR | FLASH_FLAG_PGAERR |
                           FLASH_FLAG_PGPERR | FLASH_FLAG_PGSERR);
}

/** True when @p addr is inside any configured flash bank. */
static bool prv_IsFlashAddress(uint32_t addr)
{
    return (addr >= FLASH_BASE) && (addr <= FLASH_END);
}

/** True when @p addr can be an initial stack pointer (main SRAM window). */
static bool prv_IsSRAMAddress(uint32_t addr)
{
    /* Main SRAM on STM32F4 starts at 0x20000000.  320 KB covers the
     * largest variant (F469/F479); adjust the upper bound if needed. */
    return (addr >= 0x20000000UL) && (addr < 0x20050000UL);
}

/* =========================================================================
 * § Lifecycle
 * ========================================================================= */

BSP_Flash_Status BSP_Flash_Init(const BSP_Flash_DeviceInfo *pDevice)
{
    if (pDevice == NULL || pDevice->banks == NULL || pDevice->numBanks == 0U)
    {
        return BSP_FLASH_ERR_INVALID_ARG;
    }
    s_pDevice = pDevice;
    return BSP_FLASH_OK;
}

const BSP_Flash_DeviceInfo *BSP_Flash_GetDeviceInfo(void)
{
    return s_pDevice;
}

/* =========================================================================
 * § Capability query functions
 *
 * These are the ONLY place that reads the feature flags.  All other
 * functions call these instead of inspecting the struct directly, so adding
 * a new device means touching only the descriptor section above.
 * ========================================================================= */

bool BSP_Flash_IsSupport_DualBank(void)
{
    return (s_pDevice != NULL) && (s_pDevice->numBanks > 1U);
}

bool BSP_Flash_IsSupport_DualBoot(void)
{
    return (s_pDevice != NULL) && s_pDevice->features.dualBoot;
}

bool BSP_Flash_IsSupport_PCROP(void)
{
    return (s_pDevice != NULL) && s_pDevice->features.pcrop;
}

bool BSP_Flash_IsSupport_RAMFunctions(void)
{
    return (s_pDevice != NULL) && s_pDevice->features.ramFunctions;
}

/* =========================================================================
 * § Erase and Program
 * ========================================================================= */

BSP_Flash_Status BSP_Flash_EraseSectors(uint8_t   bankIndex,
                                        uint32_t  firstSector,
                                        uint32_t  numSectors,
                                        uint32_t *pSectorError)
{
    if (s_pDevice == NULL) { return BSP_FLASH_ERR_NOT_INIT; }
    if (bankIndex >= s_pDevice->numBanks) { return BSP_FLASH_ERR_INVALID_ARG; }
    if (numSectors == 0U) { return BSP_FLASH_ERR_INVALID_ARG; }

    const BSP_Flash_BankInfo *pBank = &s_pDevice->banks[bankIndex];

    uint32_t sectorErrorLocal = 0xFFFFFFFFU;
    FLASH_EraseInitTypeDef eraseInit =
    {
        .TypeErase    = FLASH_TYPEERASE_SECTORS,
        .Banks        = pBank->halBankId,
        .Sector       = firstSector,
        .NbSectors    = numSectors,
        .VoltageRange = FLASH_VOLTAGE_RANGE_3,  /* 2.7 V – 3.6 V: 32-bit parallelism */
    };

    BSP_Flash_Status st = prv_HalToStatus(HAL_FLASH_Unlock());
    if (st != BSP_FLASH_OK) { return st; }

    prv_ClearErrorFlags();
    st = prv_HalToStatus(HAL_FLASHEx_Erase(&eraseInit, &sectorErrorLocal));

    if (pSectorError != NULL) { *pSectorError = sectorErrorLocal; }

    (void)HAL_FLASH_Lock();
    return st;
}

BSP_Flash_Status BSP_Flash_ProgramBuffer(uint32_t       destAddress,
                                         const uint8_t *pData,
                                         uint32_t       sizeBytes)
{
    if (s_pDevice == NULL)           { return BSP_FLASH_ERR_NOT_INIT;    }
    if (pData == NULL || sizeBytes == 0U) { return BSP_FLASH_ERR_INVALID_ARG; }
    if (!prv_IsFlashAddress(destAddress)) { return BSP_FLASH_ERR_INVALID_ARG; }

    /**
     * Ensure the destination address is 4-byte aligned for word programming.
     *
     * STM32 flash memory requires word-aligned addresses (multiples of 4) when using
     * FLASH_TYPEPROGRAM_WORD operations. This check prevents programming errors by
     * rejecting unaligned addresses early, avoiding potential HAL errors or data corruption.
     *
     * The mask 0x03U (binary 00000011) checks the lowest 2 bits of the address.
     * If (destAddress & 0x03U) != 0, the address is not divisible by 4, hence unaligned.
     * For example:
     *   - 0x08000000 & 0x03 = 0 (aligned)
     *   - 0x08000001 & 0x03 = 1 (unaligned)
     */
    if ((destAddress & 0x03U) != 0U) { return BSP_FLASH_ERR_INVALID_ARG; }

    BSP_Flash_Status st = prv_HalToStatus(HAL_FLASH_Unlock());
    if (st != BSP_FLASH_OK) { return st; }

    prv_ClearErrorFlags();

    /** Offset into the source data buffer, incremented by 4 bytes per word. */
    uint32_t offset = 0U;
    while (offset < sizeBytes && st == BSP_FLASH_OK)
    {
        uint32_t word      = 0xFFFFFFFFU;
        uint32_t remaining = sizeBytes - offset;
        uint32_t chunk     = (remaining >= 4U) ? 4U : remaining;
        (void)memcpy(&word, pData + offset, chunk);

        /* STM32F4 Hardware Quirks:
         * Writing 0xFFFFFFFF to an erased flash word causes the flash controller
         * to calculate and store the ECC. A subsequent write (e.g., changing 0xFF 
         * to 0x01 for dfu_confirm) will trigger a Programming Sequence Error (PGSERR)
         * because the word is no longer physically "erased".
         * To fix this, we MUST skip writing 0xFFFFFFFF. */
        if (word != 0xFFFFFFFFU)
        {
            st = prv_HalToStatus(
                HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD,
                                  destAddress + offset,
                                  (uint64_t)word));
        }
        offset += 4U;
    }

    (void)HAL_FLASH_Lock();
    return st;
}

/* =========================================================================
 * § Option Bytes
 * ========================================================================= */

BSP_Flash_Status BSP_Flash_SetRDP(uint8_t rdpLevel)
{
    if (s_pDevice == NULL) { return BSP_FLASH_ERR_NOT_INIT; }

    if ((rdpLevel != OB_RDP_LEVEL_0) &&
        (rdpLevel != OB_RDP_LEVEL_1) &&
        (rdpLevel != OB_RDP_LEVEL_2))
    {
        return BSP_FLASH_ERR_INVALID_ARG;
    }

    FLASH_OBProgramInitTypeDef ob = {0};
    HAL_FLASHEx_OBGetConfig(&ob);
    if ((uint8_t)ob.RDPLevel == rdpLevel) { return BSP_FLASH_OK; }

    ob.OptionType = OPTIONBYTE_RDP;
    ob.RDPLevel   = rdpLevel;

    BSP_Flash_Status st = prv_HalToStatus(HAL_FLASH_Unlock());
    if (st != BSP_FLASH_OK) { return st; }

    st = prv_HalToStatus(HAL_FLASH_OB_Unlock());
    if (st == BSP_FLASH_OK)
    {
        st = prv_HalToStatus(HAL_FLASHEx_OBProgram(&ob));
        if (st == BSP_FLASH_OK)
        {
            st = prv_HalToStatus(HAL_FLASH_OB_Launch()); /* triggers MCU reset */
        }
    }

    (void)HAL_FLASH_OB_Lock();
    (void)HAL_FLASH_Lock();
    return st;
}

BSP_Flash_Status BSP_Flash_SetWRP(uint32_t wrpSectorMask, bool enable)
{
    if (s_pDevice == NULL) { return BSP_FLASH_ERR_NOT_INIT; }

    FLASH_OBProgramInitTypeDef ob = {0};
    HAL_FLASHEx_OBGetConfig(&ob);

    ob.OptionType = OPTIONBYTE_WRP;
    ob.WRPSector  = wrpSectorMask;
    ob.WRPState   = enable ? OB_WRPSTATE_ENABLE : OB_WRPSTATE_DISABLE;
    ob.Banks      = FLASH_BANK_1;

    BSP_Flash_Status st = prv_HalToStatus(HAL_FLASH_Unlock());
    if (st != BSP_FLASH_OK) { return st; }

    st = prv_HalToStatus(HAL_FLASH_OB_Unlock());
    if (st == BSP_FLASH_OK)
    {
        st = prv_HalToStatus(HAL_FLASHEx_OBProgram(&ob));
        if (st == BSP_FLASH_OK)
        {
            st = prv_HalToStatus(HAL_FLASH_OB_Launch()); /* triggers MCU reset */
        }
    }

    (void)HAL_FLASH_OB_Lock();
    (void)HAL_FLASH_Lock();
    return st;
}

BSP_Flash_Status BSP_Flash_SetPCROP(uint32_t pcropSectorMask, bool enable)
{
    if (s_pDevice == NULL)              { return BSP_FLASH_ERR_NOT_INIT;    }
    if (!BSP_Flash_IsSupport_PCROP())   { return BSP_FLASH_ERR_NOT_SUPPORT; }

/*
 * The PCROP HAL path uses FLASH_AdvOBProgramInitTypeDef which is only
 * declared on PCROP-capable devices.  This is the only #if in a function
 * body – it is unavoidable because the type itself does not exist at compile
 * time on non-PCROP devices.  All runtime capability logic is still handled
 * via the IsSupport check above.
 */
#if _BSP_FLASH_PCROP_CAPABLE

    FLASH_AdvOBProgramInitTypeDef advOb = {0};
    advOb.OptionType  = OPTIONBYTE_PCROP;
    advOb.PCROPState  = enable ? OB_PCROP_STATE_ENABLE : OB_PCROP_STATE_DISABLE;
    HAL_FLASHEx_AdvOBGetConfig(&advOb);

#  if _BSP_FLASH_DUAL_BOOT_CAPABLE  /* dual-bank PCROP uses SectorsBank1/2 */
    if (enable)
    {
        advOb.SectorsBank1 |= (uint16_t)(pcropSectorMask & 0x0FFFU);
    }
    else
    {
        advOb.SectorsBank1 &= (uint16_t)(~(pcropSectorMask & 0x0FFFU));
    }
#  else                              /* single-bank PCROP uses Sectors field */
    if (enable)
    {
        advOb.Sectors |= (uint16_t)(pcropSectorMask & 0x0FFFU);
    }
    else
    {
        advOb.Sectors &= (uint16_t)(~(pcropSectorMask & 0x0FFFU));
    }
#  endif /* _BSP_FLASH_DUAL_BOOT_CAPABLE */

    BSP_Flash_Status st = prv_HalToStatus(HAL_FLASH_Unlock());
    if (st != BSP_FLASH_OK) { return st; }

    st = prv_HalToStatus(HAL_FLASH_OB_Unlock());
    if (st == BSP_FLASH_OK)
    {
        BSP_Flash_Status selSt = prv_HalToStatus(
            enable ? HAL_FLASHEx_OB_SelectPCROP() : HAL_FLASHEx_OB_DeSelectPCROP());

        if (selSt == BSP_FLASH_OK)
        {
            st = prv_HalToStatus(HAL_FLASHEx_AdvOBProgram(&advOb));
            if (st == BSP_FLASH_OK)
            {
                st = prv_HalToStatus(HAL_FLASH_OB_Launch());
            }
        }
        else
        {
            st = selSt;
        }
    }

    (void)HAL_FLASH_OB_Lock();
    (void)HAL_FLASH_Lock();
    return st;

#else
    (void)pcropSectorMask;
    (void)enable;
    return BSP_FLASH_ERR_NOT_SUPPORT; /* unreachable; kept for MISRA completeness */
#endif /* _BSP_FLASH_PCROP_CAPABLE */
}

BSP_Flash_Status BSP_Flash_SetDualBoot(bool enable)
{
    if (s_pDevice == NULL)              { return BSP_FLASH_ERR_NOT_INIT;    }
    if (!BSP_Flash_IsSupport_DualBoot()) { return BSP_FLASH_ERR_NOT_SUPPORT; }

#if _BSP_FLASH_DUAL_BOOT_CAPABLE

    FLASH_AdvOBProgramInitTypeDef advOb = {0};
    advOb.OptionType = OPTIONBYTE_BOOTCONFIG;
    HAL_FLASHEx_AdvOBGetConfig(&advOb);

    uint8_t desired = enable ? OB_DUAL_BOOT_ENABLE : OB_DUAL_BOOT_DISABLE;
    if (advOb.BootConfig == desired) { return BSP_FLASH_OK; }

    advOb.BootConfig = desired;

    BSP_Flash_Status st = prv_HalToStatus(HAL_FLASH_Unlock());
    if (st != BSP_FLASH_OK) { return st; }

    st = prv_HalToStatus(HAL_FLASH_OB_Unlock());
    if (st == BSP_FLASH_OK)
    {
        st = prv_HalToStatus(HAL_FLASHEx_AdvOBProgram(&advOb));
        if (st == BSP_FLASH_OK)
        {
            st = prv_HalToStatus(HAL_FLASH_OB_Launch()); /* triggers MCU reset */
        }
    }

    (void)HAL_FLASH_OB_Lock();
    (void)HAL_FLASH_Lock();
    return st;

#else
    (void)enable;
    return BSP_FLASH_ERR_NOT_SUPPORT;
#endif /* _BSP_FLASH_DUAL_BOOT_CAPABLE */
}

BSP_Flash_Status BSP_Flash_SetBootBank(BSP_Flash_BootBank targetBank)
{
    if (s_pDevice == NULL)               { return BSP_FLASH_ERR_NOT_INIT;    }
    if (!BSP_Flash_IsSupport_DualBoot()) { return BSP_FLASH_ERR_NOT_SUPPORT; }

    /* Bank 2 does not exist on single-bank builds that somehow passed the
     * IsSupport check – guard against it defensively. */
    if (targetBank == BSP_FLASH_BOOT_BANK_2 && s_pDevice->numBanks < 2U)
    {
        return BSP_FLASH_ERR_NOT_SUPPORT;
    }

#if _BSP_FLASH_DUAL_BOOT_CAPABLE

    /*
     * Mapping: the hardware encodes the boot target as a single bit.
     *   OB_DUAL_BOOT_DISABLE  →  always boot from Bank 1
     *   OB_DUAL_BOOT_ENABLE   →  boot from Bank 2
     *
     * Read the current OB first so that every other advanced-OB field
     * (PCROP sector masks, etc.) is preserved across the write.
     */
    FLASH_AdvOBProgramInitTypeDef advOb = {0};
    advOb.OptionType = OPTIONBYTE_BOOTCONFIG;
    HAL_FLASHEx_AdvOBGetConfig(&advOb);

    uint8_t desired = (targetBank == BSP_FLASH_BOOT_BANK_2)
                      ? OB_DUAL_BOOT_ENABLE
                      : OB_DUAL_BOOT_DISABLE;

    /* Nothing to program if the OB already matches the requested state. */
    if (advOb.BootConfig == desired) { return BSP_FLASH_OK; }

    advOb.BootConfig = desired;

    BSP_Flash_Status st = prv_HalToStatus(HAL_FLASH_Unlock());
    if (st != BSP_FLASH_OK) { return st; }

    st = prv_HalToStatus(HAL_FLASH_OB_Unlock());
    if (st == BSP_FLASH_OK)
    {
        st = prv_HalToStatus(HAL_FLASHEx_AdvOBProgram(&advOb));
        if (st == BSP_FLASH_OK)
        {
            st = prv_HalToStatus(HAL_FLASH_OB_Launch()); /* triggers MCU reset */
        }
    }

    (void)HAL_FLASH_OB_Lock();
    (void)HAL_FLASH_Lock();
    return st;

#else
    (void)targetBank;
    return BSP_FLASH_ERR_NOT_SUPPORT;
#endif
}

BSP_Flash_Status BSP_Flash_GetBootBank(BSP_Flash_BootBank *pBank)
{
    if (s_pDevice == NULL)               { return BSP_FLASH_ERR_NOT_INIT;    }
    if (pBank == NULL)                   { return BSP_FLASH_ERR_INVALID_ARG; }
    if (!BSP_Flash_IsSupport_DualBoot()) { return BSP_FLASH_ERR_NOT_SUPPORT; }

#if _BSP_FLASH_DUAL_BOOT_CAPABLE

    FLASH_AdvOBProgramInitTypeDef advOb = {0};
    advOb.OptionType = OPTIONBYTE_BOOTCONFIG;
    HAL_FLASHEx_AdvOBGetConfig(&advOb);

    *pBank = (advOb.BootConfig == OB_DUAL_BOOT_ENABLE)
             ? BSP_FLASH_BOOT_BANK_2
             : BSP_FLASH_BOOT_BANK_1;

    return BSP_FLASH_OK;

#else
    (void)pBank;
    return BSP_FLASH_ERR_NOT_SUPPORT;
#endif
}

BSP_Flash_Status BSP_Flash_SetBORLevel(uint8_t borLevel)
{
    if (s_pDevice == NULL) { return BSP_FLASH_ERR_NOT_INIT; }

    FLASH_OBProgramInitTypeDef ob = {0};
    HAL_FLASHEx_OBGetConfig(&ob);
    if (ob.BORLevel == borLevel) { return BSP_FLASH_OK; }

    ob.OptionType = OPTIONBYTE_BOR;
    ob.BORLevel   = borLevel;

    BSP_Flash_Status st = prv_HalToStatus(HAL_FLASH_Unlock());
    if (st != BSP_FLASH_OK) { return st; }

    st = prv_HalToStatus(HAL_FLASH_OB_Unlock());
    if (st == BSP_FLASH_OK)
    {
        st = prv_HalToStatus(HAL_FLASHEx_OBProgram(&ob));
        if (st == BSP_FLASH_OK)
        {
            st = prv_HalToStatus(HAL_FLASH_OB_Launch()); /* triggers MCU reset */
        }
    }

    (void)HAL_FLASH_OB_Lock();
    (void)HAL_FLASH_Lock();
    return st;
}

/* =========================================================================
 * § RAM-resident Flash interface control
 * ========================================================================= */

BSP_Flash_Status BSP_Flash_StopInterfaceClock(void)
{
    if (s_pDevice == NULL)                    { return BSP_FLASH_ERR_NOT_INIT;    }
    if (!BSP_Flash_IsSupport_RAMFunctions())  { return BSP_FLASH_ERR_NOT_SUPPORT; }

#if _BSP_FLASH_RAMFUNC_CAPABLE
    return prv_HalToStatus(HAL_FLASHEx_StopFlashInterfaceClk());
#else
    return BSP_FLASH_ERR_NOT_SUPPORT;
#endif
}

BSP_Flash_Status BSP_Flash_StartInterfaceClock(void)
{
    if (s_pDevice == NULL)                    { return BSP_FLASH_ERR_NOT_INIT;    }
    if (!BSP_Flash_IsSupport_RAMFunctions())  { return BSP_FLASH_ERR_NOT_SUPPORT; }

#if _BSP_FLASH_RAMFUNC_CAPABLE
    return prv_HalToStatus(HAL_FLASHEx_StartFlashInterfaceClk());
#else
    return BSP_FLASH_ERR_NOT_SUPPORT;
#endif
}

BSP_Flash_Status BSP_Flash_EnableSleepMode(void)
{
    if (s_pDevice == NULL)                    { return BSP_FLASH_ERR_NOT_INIT;    }
    if (!BSP_Flash_IsSupport_RAMFunctions())  { return BSP_FLASH_ERR_NOT_SUPPORT; }

#if _BSP_FLASH_RAMFUNC_CAPABLE
    return prv_HalToStatus(HAL_FLASHEx_EnableFlashSleepMode());
#else
    return BSP_FLASH_ERR_NOT_SUPPORT;
#endif
}

BSP_Flash_Status BSP_Flash_DisableSleepMode(void)
{
    if (s_pDevice == NULL)                    { return BSP_FLASH_ERR_NOT_INIT;    }
    if (!BSP_Flash_IsSupport_RAMFunctions())  { return BSP_FLASH_ERR_NOT_SUPPORT; }

#if _BSP_FLASH_RAMFUNC_CAPABLE
    return prv_HalToStatus(HAL_FLASHEx_DisableFlashSleepMode());
#else
    return BSP_FLASH_ERR_NOT_SUPPORT;
#endif
}

/* =========================================================================
 * § Jump to application
 * ========================================================================= */

typedef void (*pFunction)(void);

BSP_Flash_Status BSP_Flash_JumpToApplication(uint32_t appAddress)
{
    if (s_pDevice == NULL) { return BSP_FLASH_ERR_NOT_INIT; }

    /* Validation – no system state is touched before all three pass */
    if (*(__IO uint32_t *)appAddress == 0xFFFFFFFFU) { return BSP_FLASH_ERR_INVALID_ARG; }

    uint32_t initialSP     = *(__IO uint32_t *)(appAddress);
    uint32_t resetHandler  = *(__IO uint32_t *)(appAddress + 4U);

    if (!prv_IsSRAMAddress(initialSP))                 { return BSP_FLASH_ERR_INVALID_ARG; }
    if ((resetHandler & 0x01U) == 0U)                  { return BSP_FLASH_ERR_INVALID_ARG; }
    if (!prv_IsFlashAddress(resetHandler & ~0x01U))    { return BSP_FLASH_ERR_INVALID_ARG; }

    /* De-initialise peripherals */
    HAL_SuspendTick();
    SysTick->CTRL = 0U;
    SysTick->LOAD = 0U;
    SysTick->VAL  = 0U;

    for (uint32_t i = 0U; i < 8U; i++)
    {
        NVIC->ICER[i] = 0xFFFFFFFFU;
        NVIC->ICPR[i] = 0xFFFFFFFFU;
    }

    __DSB();
    __ISB();

    SCB->VTOR = appAddress;
    __set_MSP(initialSP);

    ((pFunction)resetHandler)();

    for (;;) { /* unreachable trap */ }
}

/* =========================================================================
 * § Utility
 * ========================================================================= */

uint32_t BSP_Flash_GetLastHALError(void)
{
    return HAL_FLASH_GetError();
}