#include "weact_stm32446.h"

/**
  * @brief  This function is executed in case of error occurrence.
  * @param  None
  * @retval None
  */
void BSP_Error_Handler(void)
{
#ifdef USE_FREERTOS
  __disable_irq();
#endif
  while(1)
  {
    BSP_LED1_TOGGLE();
    BSP_Delay(50);
  }
}
