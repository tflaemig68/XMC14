/*
 * main.c
 *
 *  Created on: 2026 Jul 07 15:22:30
 *  Author: tobia
 */

/** @brief Port/Pin-Paar der LED fuer das Lebenszeichen (P0.7). */
#define myLED1 XMC_GPIO_PORT0, 7


#include "DAVE.h"                 //Declarations from DAVE Code Generation (includes SFR declaration)

/**

 * @brief main() - Application entry point
 *
 * <b>Details of function</b><br>
 * This routine is the application entry point. It is invoked by the device startup code. It is responsible for
 * invoking the APP initialization dispatcher routine - DAVE_Init() and hosting the place-holder for user application
 * code.
 */

int main(void)
{
  DAVE_STATUS_t status;

  status = DAVE_Init();           /* Initialization of DAVE APPs  */

  XMC_GPIO_CONFIG_t gpio_config =
  {
      .mode = XMC_GPIO_MODE_OUTPUT_PUSH_PULL,
      .output_level = XMC_GPIO_OUTPUT_LEVEL_LOW
  };

 // XMC_GPIO_Init(myLED1, &gpio_config);


  if (status != DAVE_STATUS_SUCCESS)
  {
    /* Placeholder for error handler code. The while loop below can be replaced with an user error handler. */
    XMC_DEBUG("DAVE APPs initialization failed\n");

    while(1U)
    {

    }
  }
  PWM_SetDutyCycle(&PWM_LED1, 8000); // set duty cycle to 10%
  PWM_SetDutyCycle(&PWM_FAN, 8000); // set duty cycle to 10%

  /* Placeholder for user application code. The while loop below can be replaced with user application code. */
  while(1U)
  {

  }
}
