#ifndef __WEACT_STM32446_H
#define __WEACT_STM32446_H

#ifdef __cplusplus
 extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f4xx_hal.h"
#include "stdbool.h"
#include "stdint.h"
#include "stdio.h"

#ifdef USE_FREERTOS
    #include "FreeRTOS.h"
    #include "cmsis_os.h"
    #include "task.h"
    #include "queue.h"
    #include "semphr.h"
    #include "timers.h"
#endif /* USE_FREERTOS */


/* -------------------------------------------------------------- Begin System Clock Functions -------------------------------------------------------------- */
bool BSP_SystemClock_Config(void);
/* -------------------------------------------------------------- End System Clock Functions -------------------------------------------------------------- */



/* -------------------------------------------------------------- Begin GPIO Functions -------------------------------------------------------------- */
/* BUTTON */
#define BUTTON_GPIO_PIN                      GPIO_PIN_13
#define BUTTON_GPIO_PORT                     GPIOC
#define BUTTON_GPIO_CLK_ENABLE()             __HAL_RCC_GPIOC_CLK_ENABLE()
#ifndef USE_BUTTON_DETECT_IT
    #define BUTTON_GPIO_MODE                    GPIO_MODE_INPUT
    #define BUTTON_GPIO_PULL                    GPIO_PULLDOWN
    #define BUTTON_GPIO_SPEED                   GPIO_SPEED_LOW
    #define BSP_BUTTON_IS_PRESSED()            (HAL_GPIO_ReadPin(BUTTON_GPIO_PORT, BUTTON_GPIO_PIN) == GPIO_PIN_RESET)
#else
    #define BUTTON_GPIO_MODE                    GPIO_MODE_IT_RISING_FALLING
    #define BUTTON_GPIO_PULL                    GPIO_PULLDOWN
    #define BUTTON_GPIO_SPEED                   GPIO_SPEED_FAST
    #define BUTTON_EXTI_IRQn                    EXTI15_10_IRQn
#endif

/* LED1 */
#define LED1_GPIO_PIN                       GPIO_PIN_2
#define LED1_GPIO_MODE                      GPIO_MODE_OUTPUT_PP
#define LED1_GPIO_PULL                      GPIO_NOPULL
#define LED1_GPIO_PORT                      GPIOB
#define LED1_GPIO_CLK_ENABLE()              __HAL_RCC_GPIOB_CLK_ENABLE()
#define BSP_LED1_ON()                       HAL_GPIO_WritePin(LED1_GPIO_PORT, LED1_GPIO_PIN, GPIO_PIN_SET)
#define BSP_LED1_OFF()                      HAL_GPIO_WritePin(LED1_GPIO_PORT, LED1_GPIO_PIN, GPIO_PIN_RESET)
#define BSP_LED1_TOGGLE()                   HAL_GPIO_TogglePin(LED1_GPIO_PORT, LED1_GPIO_PIN)

#define BSP_GPIO_MAX_INTERRUPT_NUMBER       16

/* GPIO callback type */
typedef void (*GPIO_Callback_t)(void);

typedef struct
{
    uint16_t GPIO_Pin;
    GPIO_Callback_t gpio_callback;
} GPIO_Callback_Struct_t;

/* Funtions GPIO */
bool BSP_GPIO_Init(void);
void BSP_GPIO_SetCallback(GPIO_Callback_t callback, uint16_t GPIO_Pin);
/* -------------------------------------------------------------- End GPIO Functions -------------------------------------------------------------- */



/* -------------------------------------------------------------- Begin I2C Functions -------------------------------------------------------------- */
#define I2C_HANDLER                         hi2c1
#define I2C1_INSTANCE                       I2C1
#define I2C1_CLOCK_SPEED                    400000
#define I2C1_PIN_SCL                        GPIO_PIN_6
#define I2C1_PIN_SDA                        GPIO_PIN_7
#define I2C1_GPIO_PORT_SCL                  GPIOB
#define I2C1_GPIO_PORT_SDA                  GPIOB
#define I2C1_GPIO_CLK_ENABLE()              __HAL_RCC_GPIOB_CLK_ENABLE()

/* Funtions I2C */
bool BSP_I2C1_Init(void);
bool BSP_I2C_Check_Device_ID(uint8_t addr);
/* -------------------------------------------------------------- End I2C Functions -------------------------------------------------------------- */



/* -------------------------------------------------------------- Begin SPI Functions -------------------------------------------------------------- */
#define SPI1_INSTANCE                       SPI1
#define SPI1_GPIO_CLK_ENABLE()              __HAL_RCC_GPIOA_CLK_ENABLE()
#define SPI1_PIN_CS                         GPIO_PIN_4
#define SPI1_GPIO_PORT_CS                   GPIOA 
#define SPI1_PIN_CE                         GPIO_PIN_3
#define SPI1_GPIO_PORT_CE                   GPIOA 
#define SPI1_PIN_IRQ                        GPIO_PIN_2  // NRF24L01P_IRQ_PIN, không phải chuẩn SPI
#define SPI1_GPIO_PORT_IRQ                  GPIOA       // NRF24L01P_IRQ_PORT, không phải chuẩn SPI
#define SPI1_IRQ_IRQn                       EXTI2_IRQn
#define SPI1_PIN_SCK                        GPIO_PIN_5
#define SPI1_PIN_MISO                       GPIO_PIN_6
#define SPI1_PIN_MOSI                       GPIO_PIN_7
#define SPI1_GPIO_PORT_SCK                  GPIOA
#define SPI1_GPIO_PORT_MISO                 GPIOA
#define SPI1_GPIO_PORT_MOSI                 GPIOA
#define SPI1_BAUDRATEPRESCALER              SPI_BAUDRATEPRESCALER_64
#define SPI1_MODE                           SPI_MODE_MASTER
#define SPI1_DIRECTION                      SPI_DIRECTION_2LINES
#define SPI1_DATASIZE                       SPI_DATASIZE_8BIT
#define SPI1_CLKPOLARITY                    SPI_POLARITY_LOW
#define SPI1_CLKPHASE                       SPI_PHASE_1EDGE
#define SPI1_FIRSTBIT                       SPI_FIRSTBIT_MSB
#define SPI1_TIMODE                         SPI_TIMODE_DISABLE
#define SPI1_CRCCALCULATION                 SPI_CRCCALCULATION_DISABLE
#define SPI1_CRCPOLYNOMIAL                  10
/* Funtions SPI */
bool BSP_SPI1_Init(void);
/* -------------------------------------------------------------- End SPI Functions -------------------------------------------------------------- */



/* -------------------------------------------------------------- Begin SDIO Functions -------------------------------------------------------------- */
#define SD_DETECT_PIN                        GPIO_PIN_8
#define SD_DETECT_GPIO_PORT                  GPIOA
#define SD_DETECT_GPIO_CLK_ENABLE()          __HAL_RCC_GPIOA_CLK_ENABLE()
#ifndef USE_SD_DETECT_IT
    #define SD_DETECT_GPIO_MODE                 GPIO_MODE_INPUT
    #define SD_DETECT_GPIO_PULL                 GPIO_PULLUP
    #define SD_DETECT_GPIO_SPEED                GPIO_SPEED_LOW
    #define BSP_SD_DETECT_IS_DETECTED()         (HAL_GPIO_ReadPin(SD_DETECT_GPIO_PORT, SD_DETECT_PIN) == GPIO_PIN_SET)
#else
    #define SD_DETECT_GPIO_MODE                 GPIO_MODE_IT_RISING_FALLING
    #define SD_DETECT_GPIO_PULL                 GPIO_PULLUP
    #define SD_DETECT_GPIO_SPEED                GPIO_SPEED_FAST
    #define SD_DETECT_EXTI_IRQn                 EXTI9_5_IRQn
#endif
#define BSP_SD_CardInfo                     HAL_SD_CardInfoTypeDef
#define MSD_OK                              ((uint8_t)0x00)
#define MSD_ERROR                           ((uint8_t)0x01)
#define MSD_ERROR_SD_NOT_PRESENT            ((uint8_t)0x02)
#define SD_TRANSFER_OK                      ((uint8_t)0x00)
#define SD_TRANSFER_BUSY                    ((uint8_t)0x01)
#define SD_PRESENT                          ((uint8_t)0x01)
#define SD_NOT_PRESENT                      ((uint8_t)0x00)
#define SD_DATATIMEOUT                      ((uint32_t)100000000)
#define SD_BUSWIDE                          SDIO_BUS_WIDE_4B

/* SDIO GPIO Interface */
#define SD_GPIO_CLK_ENABLE()                do  { \
                                                    __HAL_RCC_GPIOC_CLK_ENABLE(); \
                                                    __HAL_RCC_GPIOD_CLK_ENABLE(); \
                                                } while(0)
#define SD_GPIO_PIN_D0                       GPIO_PIN_8
#define SD_GPIO_PORT_D0                      GPIOC
#define SD_GPIO_PIN_D1                       GPIO_PIN_9
#define SD_GPIO_PORT_D1                      GPIOC
#define SD_GPIO_PIN_D2                       GPIO_PIN_10
#define SD_GPIO_PORT_D2                      GPIOC
#define SD_GPIO_PIN_D3                       GPIO_PIN_11
#define SD_GPIO_PORT_D3                      GPIOC
#define SD_GPIO_PIN_CK                       GPIO_PIN_12
#define SD_GPIO_PORT_CK                      GPIOC
#define SD_GPIO_PIN_CMD                      GPIO_PIN_2
#define SD_GPIO_PORT_CMD                     GPIOD

/* DMA definitions for SD DMA transfer */
#define SD_DMAx_CLK_ENABLE()              __HAL_RCC_DMA2_CLK_ENABLE()
#define SD_DMAx_Tx_CHANNEL                DMA_CHANNEL_4
#define SD_DMAx_Rx_CHANNEL                DMA_CHANNEL_4
#define SD_DMAx_Tx_STREAM                 DMA2_Stream6  
#define SD_DMAx_Rx_STREAM                 DMA2_Stream3  
#define SD_DMAx_Tx_IRQn                   DMA2_Stream6_IRQn
#define SD_DMAx_Rx_IRQn                   DMA2_Stream3_IRQn
#define BSP_SD_IRQHandler                 SDIO_IRQHandler
#define BSP_SD_DMA_Tx_IRQHandler          DMA2_Stream6_IRQHandler   
#define BSP_SD_DMA_Rx_IRQHandler          DMA2_Stream3_IRQHandler 

/* Funtions SDIO */
uint8_t BSP_SD_Init(void);
uint8_t BSP_SD_DeInit(void);
uint8_t BSP_SD_ITConfig(void);
uint8_t BSP_SD_ReadBlocks(uint32_t *pData, uint32_t ReadAddr, uint32_t NumOfBlocks, uint32_t Timeout);
uint8_t BSP_SD_WriteBlocks(uint32_t *pData, uint32_t WriteAddr, uint32_t NumOfBlocks, uint32_t Timeout);
uint8_t BSP_SD_ReadBlocks_DMA(uint32_t *pData, uint32_t ReadAddr, uint32_t NumOfBlocks);
uint8_t BSP_SD_WriteBlocks_DMA(uint32_t *pData, uint32_t WriteAddr, uint32_t NumOfBlocks);
uint8_t BSP_SD_Erase(uint32_t StartAddr, uint32_t EndAddr);
uint8_t BSP_SD_GetCardState(void);
uint8_t BSP_SD_IsDetected(void);
void    BSP_SD_GetCardInfo(HAL_SD_CardInfoTypeDef *CardInfo);
void    BSP_SD_Detect_MspInit(void);
void    BSP_SD_MspDeInit(SD_HandleTypeDef *hsd);
void    BSP_SD_AbortCallback(void);
void    BSP_SD_WriteCpltCallback(void);
void    BSP_SD_ReadCpltCallback(void);
void    BSP_SD_HardwareRecover(void);

/* -------------------------------------------------------------- End SDIO Functions -------------------------------------------------------------- */



/* -------------------------------------------------------------- Begin USBH-Host Functions -------------------------------------------------------------- */
#define USBHOST_RCC_CLK_ENABLE()                __HAL_RCC_GPIOA_CLK_ENABLE()
#define USBHOST_DM_PIN                          GPIO_PIN_11
#define USBHOST_DP_PIN                          GPIO_PIN_12
#define USBHOST_GPIO_PORT_DM                    GPIOA
#define USBHOST_GPIO_PORT_DP                    GPIOA
#define USBHOST_GPIO_AF                         GPIO_AF10_OTG_FS

/* Funtions USBH-Host */
// bool BSP_USB_HOST_Init(void);
/* -------------------------------------------------------------- End USBH-Host Functions -------------------------------------------------------------- */



/* -------------------------------------------------------------- Begin TIM Functions -------------------------------------------------------------- */
/* --------------------------- TIM3 --------------------------- */
#define TIM3_HANDLE					htim3
#define TIM3_INSTANCE				TIM3
#define TIM3_PRESCALER				90
#define TIM3_COUNTERMODE			TIM_COUNTERMODE_UP
#define TIM3_PERIOD					100
#define TIM3_CLOCKDIVISION			TIM_CLOCKDIVISION_DIV1
#define TIM3_AUTORELOADPRELOAD		TIM_AUTORELOAD_PRELOAD_ENABLE
#define TIM3_CLOCKSOURCE			TIM_CLOCKSOURCE_INTERNAL
#define TIM3_MASTEROUTPUTTRIGGER	TIM_TRGO_RESET
#define TIM3_MASTERSLAVEMODE		TIM_MASTERSLAVEMODE_DISABLE
#define TIM3_OCMODE					TIM_OCMODE_PWM1
#define TIM3_PULSE					50
#define TIM3_OCPOLARITY				TIM_OCPOLARITY_HIGH
#define TIM3_OCFASTMODE				TIM_OCFAST_DISABLE		

#define TIM3_RCC_CLK_ENABLE()		do  {   \
                                            __HAL_RCC_GPIOA_CLK_ENABLE(); \
                                            __HAL_RCC_GPIOB_CLK_ENABLE(); \
                                            __HAL_RCC_GPIOC_CLK_ENABLE(); \
                                        } while(0)

#define TIM3_CH1_PORT				GPIOA
#define TIM3_CH1_PIN				GPIO_PIN_6
#define TIM3_CH1_MODE				GPIO_MODE_AF_PP
#define TIM3_CH1_FULL				GPIO_NOPULL
#define TIM3_CH1_SPEED				GPIO_SPEED_FREQ_HIGH
#define TIM3_CH1_ALTERNATE			GPIO_AF2_TIM3

#define TIM3_CH2_PORT				GPIOC
#define TIM3_CH2_PIN				GPIO_PIN_7
#define TIM3_CH2_MODE				GPIO_MODE_AF_PP
#define TIM3_CH2_FULL				GPIO_NOPULL
#define TIM3_CH2_SPEED				GPIO_SPEED_FREQ_HIGH
#define TIM3_CH2_ALTERNATE			GPIO_AF2_TIM3

#define TIM3_CH3_PORT				GPIOB
#define TIM3_CH3_PIN				GPIO_PIN_0
#define TIM3_CH3_MODE				GPIO_MODE_AF_PP
#define TIM3_CH3_FULL				GPIO_NOPULL
#define TIM3_CH3_SPEED				GPIO_SPEED_FREQ_HIGH
#define TIM3_CH3_ALTERNATE			GPIO_AF2_TIM3

#define TIM3_CH4_PORT				GPIOB
#define TIM3_CH4_PIN				GPIO_PIN_0
#define TIM3_CH4_MODE				GPIO_MODE_AF_PP
#define TIM3_CH4_FULL				GPIO_NOPULL
#define TIM3_CH4_SPEED				GPIO_SPEED_FREQ_HIGH
#define TIM3_CH4_ALTERNATE			GPIO_AF2_TIM3

#define TIM3_DMA_HANDLE					hdma_tim3_ch4_up
#define TIM3_DMA_INSTANCE				DMA1_Stream2
#define TIM3_DMA_CHANNEL				DMA_CHANNEL_5
#define TIM3_DMA_DIRECTION				DMA_PERIPH_TO_MEMORY
#define TIM3_DMA_PERIPHINC				DMA_PINC_DISABLE
#define TIM3_DMA_MEMINC					DMA_MINC_ENABLE
#define TIM3_DMA_PERIPHDATAALIGNMENT	DMA_PDATAALIGN_HALFWORD
#define TIM3_DMA_MEMDATAALIGNMENT		DMA_MDATAALIGN_HALFWORD
#define TIM3_DMA_MODE					DMA_NORMAL
#define TIM3_DMA_PRIORITY				DMA_PRIORITY_LOW
#define TIM3_DMA_FIFOMODE				DMA_FIFOMODE_DISABLE

#ifndef USE_FREERTOS
  #define PRIORITY_TIM3_IRQ         80
#else
  #define PRIORITY_TIM3_IRQ         configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY - 2
#endif


/* Funtions TIM3 */
bool BSP_TIM3_Init(void);
// void Stepper_Start_DMA_TIM3(uint16_t *buf, uint32_t nSteps, uint32_t pulse_us, GPIO_PinState dir);
// void Stepper_Generate_TrapezoidIntervals(uint16_t *buf, uint32_t nSteps, float v_start, float v_max, float accel);
void Stepper_Start_Fixed(uint32_t nCycles, uint32_t period_us, uint32_t pulse_us);

/* --------------------------- TIM14 --------------------------- */
#define TIME14_NAME_INSTANCE TIM14
#define TIME14_PRESCALER     999
#define TIME14_PERIOD        9999
#define TIME14_COUNTER_MODE  TIM_COUNTERMODE_UP
#define TIM14_CLOCKDIVISION  TIM_CLOCKDIVISION_DIV1
#define TIME14_IRQ           TIM8_TRG_COM_TIM14_IRQn

#ifndef USE_FREERTOS
  #define PRIORITY_TIM14_IRQ         80
#else
  #define PRIORITY_TIM14_IRQ         configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY - 2
#endif

/* TIM14 callback type */
typedef void (*TIM14_Callback_t)(void);

/* Functions TIM14 */
bool BSP_TIM14_Init(void);
void BSP_TIM14_SetCallback(TIM14_Callback_t ntim14cb);

/* --------------------------- TIM13 --------------------------- */
#define TIME13_NAME_INSTANCE TIM13
/* -------------------------------------------------------------- End TIM Functions -------------------------------------------------------------- */

/* -------------------------------------------------------------- Begin UART Functions -------------------------------------------------------------- */
extern UART_HandleTypeDef               huart1;
extern DMA_HandleTypeDef                hdma_usart1_rx;
extern DMA_HandleTypeDef                hdma_usart1_tx;

#define __HAL_RCC_USART1_GPIO_ENABLE()  __HAL_RCC_GPIOA_CLK_ENABLE()
#define __HAL_RCC_USART1_GPIO_DISABLE() __HAL_RCC_USART1_CLK_DISABLE()
#define __HAL_DMA_USART1_GPIO_ENABLE()  __HAL_RCC_DMA2_CLK_ENABLE()

#define USART1_HANDLE                   huart1
#define USART1_NAME_INSTANCE            USART1
#define USART1_BAUDRATE                 250000
#define USART1_WORDLENGTH               UART_WORDLENGTH_8B
#define USART1_STOPBITS                 UART_STOPBITS_1
#define USART1_PARITY                   UART_PARITY_NONE
#define USART1_MODE                     UART_MODE_TX_RX
#define USART1_HWCONTROL                UART_HWCONTROL_NONE
#define USART1_OVERSAMPLING             UART_OVERSAMPLING_16
#define USART1_TX_PIN                   GPIO_PIN_9
#define USART1_RX_PIN                   GPIO_PIN_10
#define USART1_TX_PORT                  GPIOA
#define USART1_RX_PORT                  GPIOA

#define USART1_TX_DMA_STREAM            DMA2_Stream7
#define USART1_TX_DMA_CHANNEL           DMA_CHANNEL_4
#define USART1_TX_DIRECTION             DMA_MEMORY_TO_PERIPH
#define USART1_TX_PERIPH_INC            DMA_PINC_DISABLE
#define USART1_TX_MEM_INC               DMA_MINC_ENABLE
#define USART1_TX_PERIPH_DATA_ALIGN     DMA_PDATAALIGN_BYTE
#define USART1_TX_MEM_DATA_ALIGN        DMA_MDATAALIGN_BYTE
#define USART1_TX_MODE                  DMA_NORMAL
#define USART1_TX_PRIORITY              DMA_PRIORITY_HIGH
#define USART1_TX_FIFO_MODE             DMA_FIFOMODE_DISABLE
#define USART1_TX_DMA_IRQn              DMA2_Stream7_IRQn


#define USART1_RX_DMA_STREAM            DMA2_Stream2
#define USART1_RX_DMA_CHANNEL           DMA_CHANNEL_4
#define USART1_RX_DIRECTION             DMA_PERIPH_TO_MEMORY
#define USART1_RX_PERIPH_INC            DMA_PINC_DISABLE
#define USART1_RX_MEM_INC               DMA_MINC_ENABLE
#define USART1_RX_PERIPH_DATA_ALIGN     DMA_PDATAALIGN_BYTE
#define USART1_RX_MEM_DATA_ALIGN        DMA_MDATAALIGN_BYTE
#define USART1_RX_MODE                  DMA_NORMAL
#define USART1_RX_PRIORITY              DMA_PRIORITY_HIGH
#define USART1_RX_FIFO_MODE             DMA_FIFOMODE_DISABLE
#define USART1_RX_DMA_IRQn              DMA2_Stream2_IRQn

#ifndef USE_FREERTOS
  #define PRIORITY_USART1_IRQ         81
  #define PRIORITY_USART1_TX_DMA_IRQ  81
  #define PRIORITY_USART1_RX_DMA_IRQ  82 // Vì TX có thể được gọi bên trong RX nên ưu tiên RX thấp hơn TX để tránh tình trạng deadlock khi cả 2 đều có cùng mức ưu tiên
#else
  #define PRIORITY_USART1_IRQ         configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY - 1  // Mức ưu tiên của USART1 IRQ phải cao hơn mức configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY để FreeRTOS không làm gián đoạn.
  #define PRIORITY_USART1_TX_DMA_IRQ  configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY - 1  // Mức ưu tiên của DMA TX IRQ phải cao hơn mức configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY để FreeRTOS không làm gián đoạn.
  #define PRIORITY_USART1_RX_DMA_IRQ  configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY      // Vì TX có thể được gọi bên trong RX nên ưu tiên RX thấp hơn TX để tránh tình trạng deadlock khi cả 2 đều có cùng mức ưu tiên
#endif

#define STM32_PORT_MICRORL_RX_BUFFER_SIZE  1
#define STM32_PORT_MICRORL_TX_BUFFER_SIZE  256
/* USART1 callback type */
typedef void (*USART1_Callback_t)(char* received_char);

/* Funtions UART */
bool BSP_USART1_Init(void);
void BSP_UART_Print(const char* str) ;
void BSP_USART1_RegisterCallback(USART1_Callback_t callback);
HAL_UART_StateTypeDef BSP_UART1_GetStateTX(void);
void BSP_UART1_SetStateTX(HAL_UART_StateTypeDef state);
/* -------------------------------------------------------------- End UART Functions -------------------------------------------------------------- */

/* -------------------------------------------------------------- Begin Flash Functions -------------------------------------------------------------- */

#if defined(STM32F446xx)
    /* Kích thước vật lý các sector của STM32F446 */
    #define FLASH_SECTOR_16KB_SIZE     (16U * 1024U)
    #define FLASH_SECTOR_64KB_SIZE     (64U * 1024U)
    #define FLASH_SECTOR_128KB_SIZE    (128U * 1024U)
    #define FLASH_DEVICE_BANK1_SIZE    (512U * 1024U)
    #define FLASH_TOTAL_BANK1_SECTORS  (8U)
    #define FLASH_TOTAL_BANKS          (1U)

    #define FLASH_BANK1_SECTOR_0_BASE        FLASH_BASE
    #define FLASH_BANK1_SECTOR_1_BASE        (FLASH_BANK1_SECTOR_0_BASE + FLASH_SECTOR_16KB_SIZE)
    #define FLASH_BANK1_SECTOR_2_BASE        (FLASH_BANK1_SECTOR_1_BASE + FLASH_SECTOR_16KB_SIZE)
    #define FLASH_BANK1_SECTOR_3_BASE        (FLASH_BANK1_SECTOR_2_BASE + FLASH_SECTOR_16KB_SIZE)
    #define FLASH_BANK1_SECTOR_4_BASE        (FLASH_BANK1_SECTOR_3_BASE + FLASH_SECTOR_16KB_SIZE)
    #define FLASH_BANK1_SECTOR_5_BASE        (FLASH_BANK1_SECTOR_4_BASE + FLASH_SECTOR_64KB_SIZE)
    #define FLASH_BANK1_SECTOR_6_BASE        (FLASH_BANK1_SECTOR_5_BASE + FLASH_SECTOR_128KB_SIZE)
    #define FLASH_BANK1_SECTOR_7_BASE        (FLASH_BANK1_SECTOR_6_BASE + FLASH_SECTOR_128KB_SIZE)
#endif

/* =========================================================================
 * Status codes
 * ========================================================================= */

typedef enum
{
    BSP_FLASH_OK               = 0x00U,
    BSP_FLASH_ERROR            = 0x01U,
    BSP_FLASH_BUSY             = 0x02U,
    BSP_FLASH_TIMEOUT          = 0x03U,
    BSP_FLASH_ERR_INVALID_ARG  = 0x10U,  /*!< NULL pointer or bad parameter     */
    BSP_FLASH_ERR_NOT_SUPPORT  = 0x11U,  /*!< Feature absent on this device     */
    BSP_FLASH_ERR_NOT_INIT     = 0x12U,  /*!< BSP_Flash_Init() not called yet   */
} BSP_Flash_Status;

/* =========================================================================
 * Memory-map descriptor types
 * ========================================================================= */

/**
 * @brief  Physical descriptor for one flash sector.
 *
 * All fields are constant for a given device revision; the struct is always
 * stored in ROM.
 */
typedef struct
{
    uint32_t halSectorId;   /*!< FLASH_SECTOR_x constant used by HAL erase API  */
    uint32_t baseAddress;   /*!< First byte address of this sector               */
    uint32_t sizeBytes;     /*!< Sector size in bytes                            */
} BSP_Flash_SectorInfo;

/**
 * @brief  Descriptor for one flash bank.
 *
 * A single-bank device has one entry; a dual-bank device has two.
 */
typedef struct
{
    uint32_t                    halBankId;    /*!< FLASH_BANK_1 or FLASH_BANK_2  */
    uint32_t                    baseAddress;  /*!< First byte address of the bank */
    uint32_t                    totalBytes;   /*!< Total bank size in bytes        */
    uint8_t                     numSectors;   /*!< Number of sectors in this bank  */
    const BSP_Flash_SectorInfo *sectors;      /*!< Array[numSectors] in ROM        */
} BSP_Flash_BankInfo;

/**
 * @brief  Feature-capability flags for one device variant.
 *
 * These mirror the scattered #if defined(STM32Fxxx) chains in the HAL
 * headers, consolidated into a single, queryable location.
 */
typedef struct
{
    bool dualBoot;      /*!< OB_DUAL_BOOT_ENABLE bit exists (F427/F429/F437/F439/F469/F479) */
    bool pcrop;         /*!< HAL_FLASHEx_AdvOBProgram PCROP path available                  */
    bool ramFunctions;  /*!< HAL_FLASHEx_Stop/StartFlashInterfaceClk etc. available          */
} BSP_Flash_FeatureFlags;

/**
 * @brief  Top-level device flash descriptor.
 *
 * One constant instance of this struct is defined per supported MCU variant
 * (see bsp_flash.c).  Pass a pointer to BSP_Flash_Init() before calling any
 * other BSP function.
 */
typedef struct
{
    const char              *name;         /*!< Human-readable part number string */
    uint8_t                  numBanks;     /*!< 1 for single-bank, 2 for dual-bank */
    uint32_t                 totalBytes;   /*!< Total flash size across all banks   */
    const BSP_Flash_BankInfo *banks;       /*!< Array[numBanks] stored in ROM       */
    BSP_Flash_FeatureFlags   features;     /*!< Compile-time capability snapshot    */
} BSP_Flash_DeviceInfo;

/* =========================================================================
 * Pre-built device descriptors
 *
 * Declare extern here; the definitions with all sector tables live in
 * bsp_flash.c so only one translation unit owns the data.
 * ========================================================================= */

#if defined(STM32F446xx)
/** STM32F446xx – 512 KB, single bank, 8 sectors, PCROP, RAM-functions */
extern const BSP_Flash_DeviceInfo BSP_Flash_Device_STM32F446;
#else
#error "No flash descriptor defined for this device"
#endif

/* =========================================================================
 * Boot-bank selection  (dual-bank devices only)
 * ========================================================================= */

/**
 * @brief  Identifies a physical flash bank as a boot target.
 *
 * Used by both the setter and the getter so that the boot origin is always
 * expressed as a named location, never as a raw bool or a register value.
 */
typedef enum
{
    BSP_FLASH_BOOT_BANK_1 = 0U,  /*!< Boot from Bank 1 (default, always available) */
    BSP_FLASH_BOOT_BANK_2 = 1U,  /*!< Boot from Bank 2 (dual-bank devices only)    */
} BSP_Flash_BootBank;

/* =========================================================================
 * Lifecycle
 * ========================================================================= */

/**
 * @brief  Bind the BSP to a specific device descriptor.
 *
 * Must be called once before any other BSP_Flash_* function.
 * Typically called from board_init() with the correct pre-built descriptor:
 *
 *   BSP_Flash_Init(&BSP_Flash_Device_STM32F446);
 *
 * @param  pDevice  Pointer to the ROM descriptor for this board's MCU.
 * @retval BSP_FLASH_OK / BSP_FLASH_ERR_INVALID_ARG
 */
BSP_Flash_Status BSP_Flash_Init(const BSP_Flash_DeviceInfo *pDevice);

/**
 * @brief  Return the active device descriptor (NULL if not initialised).
 */
const BSP_Flash_DeviceInfo *BSP_Flash_GetDeviceInfo(void);

/* =========================================================================
 * Capability query functions
 *
 * Each returns false if BSP_Flash_Init() has not been called.
 * ========================================================================= */

/** @brief  True when the device has more than one flash bank. */
bool BSP_Flash_IsSupport_DualBank(void);

/**
 * @brief  True when the dual-boot Option Byte (OB_DUAL_BOOT_ENABLE) exists.
 *
 * Implies BSP_Flash_IsSupport_DualBank() is also true on all F4 variants.
 */
bool BSP_Flash_IsSupport_DualBoot(void);

/**
 * @brief  True when PCROP (execute-only) sector protection is available.
 *
 * Covers: F427/F437/F429/F439/F469/F479, F401, F410, F411, F446, F412x,
 * F413, F423.
 */
bool BSP_Flash_IsSupport_PCROP(void);

/**
 * @brief  True when the RAM-resident flash-clock and sleep-mode functions
 *         are present in the HAL (F410/F411/F446/F412 family).
 */
bool BSP_Flash_IsSupport_RAMFunctions(void);

/* =========================================================================
 * Erase and program
 * ========================================================================= */

/**
 * @brief  Erase a contiguous range of sectors inside one bank.
 *
 * @param  bankIndex    0-based bank index (0 for single-bank devices).
 * @param  firstSector  HAL sector ID of the first sector to erase
 *                      (e.g. FLASH_SECTOR_2).
 * @param  numSectors   Number of consecutive sectors to erase.
 * @param  pSectorError Filled with the HAL sector ID of the first failing
 *                      sector, or 0xFFFFFFFF on full success.  May be NULL.
 * @retval BSP_Flash_Status
 */
BSP_Flash_Status BSP_Flash_EraseSectors(uint8_t   bankIndex,
                                        uint32_t  firstSector,
                                        uint32_t  numSectors,
                                        uint32_t *pSectorError);

/**
 * @brief  Program a byte buffer into flash (32-bit word mode).
 *
 * @p destAddress must be 4-byte aligned.  The buffer is padded to the next
 * word boundary with 0xFF (erased state) if @p sizeBytes is not a multiple
 * of 4.  The target region must have been erased beforehand.
 *
 * @param  destAddress  Destination flash address (word-aligned).
 * @param  pData        Source data in RAM.
 * @param  sizeBytes    Number of bytes to program.
 * @retval BSP_Flash_Status
 */
BSP_Flash_Status BSP_Flash_ProgramBuffer(uint32_t       destAddress,
                                         const uint8_t *pData,
                                         uint32_t       sizeBytes);

/* =========================================================================
 * Option Bytes
 * ========================================================================= */

/**
 * @brief  Set the Read-Protection level.
 *
 * @param  rdpLevel  OB_RDP_LEVEL_0, OB_RDP_LEVEL_1, or OB_RDP_LEVEL_2.
 * @warning OB_RDP_LEVEL_2 is permanent and irreversible.
 * @note   HAL_FLASH_OB_Launch() resets the MCU; this function does not return
 *         when the level is changed.
 * @retval BSP_Flash_Status  (only returns when level was already correct)
 */
BSP_Flash_Status BSP_Flash_SetRDP(uint8_t rdpLevel);

/**
 * @brief  Enable or disable Write-Protection on a bitmask of sectors.
 *
 * @param  wrpSectorMask  OR of OB_WRP_SECTOR_x constants.
 * @param  enable         true → protect, false → remove protection.
 * @note   Triggers a system reset via OB_Launch on change.
 * @retval BSP_Flash_Status
 */
BSP_Flash_Status BSP_Flash_SetWRP(uint32_t wrpSectorMask, bool enable);

/**
 * @brief  Enable or disable PCROP (execute-only) protection.
 *
 * Returns BSP_FLASH_ERR_NOT_SUPPORT if BSP_Flash_IsSupport_PCROP() is false.
 *
 * @param  pcropSectorMask  OR of OB_PCROP_SECTOR_x constants.
 * @param  enable           true → protect, false → remove protection.
 * @note   Triggers a system reset via OB_Launch on change.
 * @retval BSP_Flash_Status
 */
BSP_Flash_Status BSP_Flash_SetPCROP(uint32_t pcropSectorMask, bool enable);

/**
 * @brief  Configure the dual-boot Option Byte.
 *
 * Returns BSP_FLASH_ERR_NOT_SUPPORT if BSP_Flash_IsSupport_DualBoot() is false.
 *
 * @param  enable  true → OB_DUAL_BOOT_ENABLE, false → OB_DUAL_BOOT_DISABLE.
 * @note   Triggers a system reset via OB_Launch.
 * @retval BSP_Flash_Status
 */
BSP_Flash_Status BSP_Flash_SetDualBoot(bool enable);

/**
 * @brief  Direct the MCU to boot from the specified bank on the next reset.
 *
 * Internally maps the target bank to the correct OB_DUAL_BOOT_ENABLE /
 * OB_DUAL_BOOT_DISABLE value, so callers never need to know how the
 * hardware encodes the selection.
 *
 *   targetBank == BSP_FLASH_BOOT_BANK_1  →  OB_DUAL_BOOT_DISABLE
 *   targetBank == BSP_FLASH_BOOT_BANK_2  →  OB_DUAL_BOOT_ENABLE
 *
 * Returns BSP_FLASH_ERR_NOT_SUPPORT on single-bank devices (Bank 2 does not
 * exist) or when BSP_Flash_Init() has not been called.
 *
 * @note  HAL_FLASH_OB_Launch() triggers a system reset; this function does
 *        not return when the Option Bytes are actually changed.
 *
 * @param  targetBank  The bank the MCU should execute from after the next reset.
 * @retval BSP_Flash_Status  (only returns when already booting from targetBank)
 */
BSP_Flash_Status BSP_Flash_SetBootBank(BSP_Flash_BootBank targetBank);

/**
 * @brief  Return which bank the MCU is currently configured to boot from.
 *
 * Reads the live Option Bytes so the answer reflects the state that will take
 * effect on the next reset, not necessarily the bank currently executing.
 * Callers that need to know the *running* bank should compare the PC or SP
 * against the bank base addresses from BSP_Flash_GetDeviceInfo().
 *
 * Returns BSP_FLASH_ERR_NOT_SUPPORT on single-bank devices.
 *
 * @param  pBank  Output: BSP_FLASH_BOOT_BANK_1 or BSP_FLASH_BOOT_BANK_2.
 * @retval BSP_Flash_Status
 */
BSP_Flash_Status BSP_Flash_GetBootBank(BSP_Flash_BootBank *pBank);

/**
 * @brief  Set the Brown-Out Reset voltage threshold.
 *
 * @param  borLevel  OB_BOR_LEVEL3 / _LEVEL2 / _LEVEL1 / OB_BOR_OFF.
 * @note   Triggers a system reset via OB_Launch on change.
 * @retval BSP_Flash_Status
 */
BSP_Flash_Status BSP_Flash_SetBORLevel(uint8_t borLevel);

/* =========================================================================
 * RAM-resident Flash interface control
 * ========================================================================= */

/**
 * @brief  Stop the Flash interface clock (power reduction).
 *
 * Returns BSP_FLASH_ERR_NOT_SUPPORT if BSP_Flash_IsSupport_RAMFunctions()
 * is false.
 * @retval BSP_Flash_Status
 */
BSP_Flash_Status BSP_Flash_StopInterfaceClock(void);

/** @brief  Restart the Flash interface clock after BSP_Flash_StopInterfaceClock(). */
BSP_Flash_Status BSP_Flash_StartInterfaceClock(void);

/** @brief  Put the Flash controller into sleep mode. */
BSP_Flash_Status BSP_Flash_EnableSleepMode(void);

/** @brief  Wake the Flash controller from sleep mode. */
BSP_Flash_Status BSP_Flash_DisableSleepMode(void);

/* =========================================================================
 * Jump to application
 * ========================================================================= */

/**
 * @brief  Validate the application vector table and branch to its reset handler.
 *
 * Performs three checks before any system state is modified:
 *   1. Word at @p appAddress must not be 0xFFFFFFFF (blank flash).
 *   2. That word (initial MSP) must fall inside a known SRAM window.
 *   3. The following word (reset handler) must be a Thumb address in Flash.
 *
 * On success: SysTick stopped, all NVIC IRQs disabled, VTOR relocated, MSP
 * reloaded, branch taken.  Never returns.
 * On failure: returns an error code without touching system state.
 *
 * @param  appAddress  Base address of the application vector table.
 * @retval BSP_Flash_Status  (only on error)
 */
BSP_Flash_Status BSP_Flash_JumpToApplication(uint32_t appAddress);

/* =========================================================================
 * Utility
 * ========================================================================= */

/** @brief  Return the raw HAL error bitmask from the last failed HAL call. */
uint32_t BSP_Flash_GetLastHALError(void);
/* -------------------------------------------------------------- End Flash Functions -------------------------------------------------------------- */

/* -------------------------------------------------------------- IWDG Functions -------------------------------------------------------------- */
#define BSP_IWDT_PRESCALER              IWDG_PRESCALER_256
#define BSP_IWDT_RELOAD                 4095

void BSP_IWDT_Init(void);
void BSP_IWDT_Feed(void);
/* -------------------------------------------------------------- End IWDG Functions -------------------------------------------------------------- */


/* -------------------------------------------------------------- BSP Delay Functions ------------------------------------------------------------------------ */
#define BSP_Delay(ms)               HAL_Delay(ms)
#define BSP_GetTick()               HAL_GetTick()
/* -------------------------------------------------------------- End BSP Delay Functions -------------------------------------------------------------------- */


/* -------------------------------------------------------------- Error Handler Functions ------------------------------------------------------------------ */
void BSP_Error_Handler(void);
/* -------------------------------------------------------------- End Error Handler Functions ------------------------------------------------------------- */

#ifdef __cplusplus
}
#endif

#endif /* __WEACT_STM32446_H */
