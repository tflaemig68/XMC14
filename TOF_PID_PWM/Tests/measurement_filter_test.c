/** @file measurement_filter_test.c
 * @brief Tests des echten Messwertfilters inklusive Auswahl per Define.
 */
#define main firmware_main
#include "../main.c"
#undef main
#define CHECK(x) do { if (!(x)) { return __LINE__; } } while (0)
static double reference;
static uint32_t sum;
static uint16_t samples[TOF_MEAN_WINDOW_SIZE];
static unsigned count, next;
static bool reference_started;

/** @brief Unabhaengige mathematische Referenz mit Gleitkommarechnung. */
static int check_sample(uint16_t value)
{
    uint16_t result = TOF_FilterDistance(value);
    if (value == TOF_VL53L0X_OUT_OF_RANGE || value == UINT16_MAX) {
        CHECK(result == TOF_VL53L0X_OUT_OF_RANGE);
        return 0;
    }
    if (TOF_USE_IIR_FILTER != 0U) {
        if (TOF_IIR_WEIGHT == 256U) { CHECK(result == value); }
        if (!reference_started) {
            CHECK(result == value);
            reference = value; reference_started = true;
        } else {
            if (TOF_IIR_WEIGHT == 64U && reference == 100.0 && value == 200U) {
                CHECK(result == 125U);
            }
            reference += ((double)TOF_IIR_WEIGHT / 256.0) * ((double)value - reference);
        }
        /* Q16 und Rundung auf mm duerfen sich von der ungerundeten Referenz
         * um hoechstens ein mm unterscheiden, auch nach langen Folgen. */
        CHECK((double)result >= reference - 1.0 && (double)result <= reference + 1.0);
    } else {
        if (count < TOF_MEAN_WINDOW_SIZE) { ++count; }
        else { sum -= samples[next]; }
        samples[next] = value; sum += value;
        next = (next + 1U) % TOF_MEAN_WINDOW_SIZE;
        CHECK(result == (sum + count / 2U) / count);
    }
    return 0;
}
#define SAMPLE(value) do { int error = check_sample(value); if (error) { return error; } } while (0)
int measurement_filter_test(void)
{
    SAMPLE(TOF_VL53L0X_OUT_OF_RANGE);
    SAMPLE(UINT16_MAX);
    SAMPLE(100U);
    SAMPLE(200U);
    /* Der erste gueltige Messwert startet sofort bei 100, nicht bei 0.
     * Standardgewicht 64: Der naechste Schritt muss exakt 125 ergeben. */
    if (TOF_USE_IIR_FILTER != 0U && TOF_IIR_WEIGHT == 64U) {
        CHECK(TOF_IIRFilter(TOF_VL53L0X_OUT_OF_RANGE) == TOF_VL53L0X_OUT_OF_RANGE);
        CHECK(TOF_IIRFilter(UINT16_MAX) == TOF_VL53L0X_OUT_OF_RANGE);
        CHECK(TOF_IIRFilter(200U) == 144U); /* 125 + .25*(200-125) = 143.75. */
        reference += 0.25 * (200.0 - reference);
    }
    SAMPLE(TOF_VL53L0X_OUT_OF_RANGE);
    SAMPLE(200U);
    SAMPLE(UINT16_MAX);
    for (unsigned i = 0U; i < 512U; ++i) {
        SAMPLE((i & 1U) ? 0U : 65534U); /* Beide Richtungen, kein Ueberlauf. */
    }
    for (unsigned i = 0U; i < 5000U; ++i) { SAMPLE(0U); }
    CHECK(TOF_FilterDistance(0U) == 0U);
    /* Ein mm Aenderung darf nicht durch gerundete gespeicherte Werte steckenbleiben. */
    for (unsigned i = 0U; i < 5000U; ++i) { SAMPLE(1U); }
    CHECK(TOF_FilterDistance(1U) == 1U);
    for (unsigned i = 0U; i < 5000U; ++i) { SAMPLE(0U); }
    CHECK(TOF_FilterDistance(0U) == 0U);
    for (unsigned i = 0U; i < 5000U; ++i) { SAMPLE(65534U); }
    CHECK(TOF_FilterDistance(65534U) == 65534U);
    return 0;
}
