/** @file adc_base_test.c
 * @brief ARM-Rechentests fuer P2.8-Skalierung und PID mit analogem Basiswert.
 * @details ADC-Register und Leistungsausgang werden nicht emuliert. Der
 * DAVE-Ergebnisaufruf liefert kontrollierte Testwerte; die eigentliche
 * Umrechnung und Reglerkopplung stammen aus dem Firmwarecode.
 */
#define main firmware_main
#include "../main.c"
#undef main
#include "../Libraries/ADC/ADC_MEASUREMENT/adc_measurement.h"
#include <math.h>
#define CHECK(condition) do { if (!(condition)) { return __LINE__; } } while (0)
static int near(float a, float b) { return a > b - 0.002f && a < b + 0.002f; }
static uint32_t fake_result;
ADC_MEASUREMENT_CHANNEL_t ADC_MEASUREMENT_Channel_A_handle;
uint32_t ADC_MEASUREMENT_GetDetailedResult(ADC_MEASUREMENT_CHANNEL_t *const handle)
{
    (void)handle;
    return fake_result;
}

int adc_base_test(void)
{
    uint32_t previous = 0U;
    ADC_MaxValue = 511U;
    CHECK(ADC_ToDutyCycle(0U) == 0U);
    CHECK(ADC_ToDutyCycle(256U) == 5009U);
    CHECK(ADC_ToDutyCycle(511U) == 10000U);
    CHECK(ADC_ToDutyCycle(512U) == 10000U && ADC_MaxValue == 512U);
    CHECK(ADC_ToDutyCycle(128U) == 2500U);
    ADC_MaxValue = 0U;
    CHECK(ADC_ToDutyCycle(0U) == 0U && ADC_MaxValue == 1U);
    CHECK(ADC_ToDutyCycle(UINT16_MAX) == 10000U && ADC_MaxValue == 4095U);
    for (unsigned raw = 0U; raw <= 4095U; ++raw) {
        uint32_t duty = ADC_ToDutyCycle((uint16_t)raw);
        CHECK(duty >= previous && duty <= 10000U);
        previous = duty;
    }
    ADC_Value = 123U;
    PWM_BaseDutyCycle = 3000U;
    fake_result = 234U; /* Ohne Valid-Flag darf kein neuer Stellwert entstehen. */
    CHECK(!ADCValue_Update() && ADC_Value == 123U && PWM_BaseDutyCycle == 3000U);
    fake_result = VADC_G_RES_VF_Msk | 4095U;
    CHECK(ADCValue_Update() && ADC_Value == 4095U && PWM_BaseDutyCycle == 10000U);
    fake_result = VADC_G_RES_VF_Msk;
    CHECK(ADCValue_Update() && ADC_Value == 0U && PWM_BaseDutyCycle == 0U);

    PIDinit(&height_pid, 1.0f, 0.0f, 0.0f, 0.05f);
    CHECK(near(TOF_PIDRunWithBase(0.0f, 7000U), 70.0f));
    CHECK(near(TOF_PIDRunWithBase(-5.0f, 7000U), 65.0f));
    CHECK(near(TOF_PIDRunWithBase(5.0f, 7000U), 75.0f));
    CHECK(near(TOF_PIDRunWithBase(1000.0f, 7000U), 100.0f));
    CHECK(near(TOF_PIDRunWithBase(-1000.0f, 7000U), 0.0f));
    CHECK(near(TOF_PIDRunWithBase(0.0f, 0U), 0.0f));
    CHECK(near(TOF_PIDRunWithBase(-5.0f, 10000U), 95.0f));
    CHECK(near(TOF_PIDRunWithBase(0.0f, UINT32_MAX), 100.0f));

    PIDinit(&height_pid, 1.0f, 1.0f, 0.0f, 0.05f);
    height_pid.ISUM = 10.0f;
    CHECK(near(TOF_PIDRunWithBase(0.0f, 8000U), 90.0f));
    CHECK(near(TOF_PIDRunWithBase(0.0f, 6000U), 70.0f));
    CHECK(near(height_pid.ISUM, 10.0f));
    height_pid.KP = 2.0f;
    CHECK(near(TOF_PIDRunWithBase(0.0f, 6000U), 70.0f));
    CHECK(near(height_pid.ISUM, 10.0f));
    height_pid.KI = 0.0f;
    CHECK(near(TOF_PIDRunWithBase(0.0f, 6000U), 60.0f));
    CHECK(height_pid.ISUM == 0.0f);

    PIDinit(&height_pid, 1.0f, 1.0f, 0.0f, 0.05f);
    for (unsigned i = 0U; i < 1000U; ++i) {
        CHECK(near(TOF_PIDRunWithBase(10.0f, 9500U), 100.0f));
    }
    CHECK(height_pid.ISUM == 0.0f); /* Anti-Windup am Gesamtausgang. */
    for (unsigned i = 0U; i < 1000U; ++i) {
        CHECK(near(TOF_PIDRunWithBase(-10.0f, 500U), 0.0f));
    }
    CHECK(height_pid.ISUM == 0.0f);
    height_pid.ISUM = 7.0f;
    height_pid.TA = 0.0f;
    CHECK(TOF_PIDRunWithBase(0.0f, 7000U) == 0.0f);
    CHECK(near(height_pid.ISUM, 7.0f));
    height_pid.TA = 0.05f;
    CHECK(TOF_PIDRunWithBase(NAN, 7000U) == 0.0f);
    CHECK(near(TOF_PIDRunWithBase(0.0f, 7000U), 77.0f));
    return 0;
}
