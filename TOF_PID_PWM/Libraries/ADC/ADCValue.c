/** @file ADCValue.c
 * @brief P2.8-Einlesefunktionen aus ADC_PMW_FAN fuer TOF_PID_PWM.
 * @details Die DAVE-APPs sind als Bibliothekskopie eingebunden. Dadurch kann
 * DAVE die uebrigen APPs des Zielprojekts regenerieren, ohne diese Ergaenzung
 * in DAVE.c zu ueberschreiben. Keine zweite Messsequenz konfigurieren.
 */
#include "ADCValue.h"
#include "ADC_MEASUREMENT/adc_measurement.h"
#include "xmc_gpio.h"

volatile uint16_t ADC_Value = 0U;
volatile uint16_t ADC_MaxValue = 511U;
volatile uint32_t PWM_BaseDutyCycle = 0U;

bool ADCValue_Init(void)
{
    /* Nur P2.8: digitalen Eingangspuffer fuer die Analogmessung abschalten. */
    XMC_GPIO_DisableDigitalInput(XMC_GPIO_PORT2, 8U);
    return ADC_MEASUREMENT_Init(&ADC_MEASUREMENT_0) == ADC_MEASUREMENT_STATUS_SUCCESS;
}

uint32_t ADC_ToDutyCycle(uint16_t adc_value)
{
    uint16_t maximum = ADC_MaxValue;
    if (adc_value > 4095U) { adc_value = 4095U; }
    if (maximum > 4095U) { maximum = 4095U; }
    if (adc_value > maximum) { maximum = adc_value; }
    if (maximum == 0U) { maximum = 1U; }
    ADC_MaxValue = maximum;
    return ((uint32_t)adc_value * 10000U) / maximum;
}

bool ADCValue_Update(void)
{
    /* Ein Registerzugriff liefert Messwert und Valid-Flag gemeinsam.
     * Nur ein als gueltig markiertes Ergebnis darf den Basiswert aendern. */
    uint32_t result = ADC_MEASUREMENT_GetDetailedResult(&ADC_MEASUREMENT_Channel_A);
    if ((result & VADC_G_RES_VF_Msk) == 0U) { return false; }
    ADC_Value = (uint16_t)((result & VADC_G_RES_RESULT_Msk) >> VADC_G_RES_RESULT_Pos);
    PWM_BaseDutyCycle = ADC_ToDutyCycle(ADC_Value);
    return true;
}
