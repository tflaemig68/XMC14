/**
 * @file ADCValue.h
 * @brief Ein einzelner Analogwert an P2.8 als PWM-Basiswert.
 * @details Die DAVE-APP-Konfiguration stammt aus ADC_PMW_FAN und liegt
 * projektlokal in Libraries/ADC. ADC_MEASUREMENT und GLOBAL_ADC werden
 * explizit initialisiert, da sie nicht Teil von DAVE_Init im Zielprojekt sind.
 * Nur P2.8 wird gemessen, mit 12 Bit und interner VDD-Referenz (hier 3,3 V).
 * Potentiometer: aeussere Anschluesse an 3,3 V/GND, Schleifer an P2.8.
 * Die Dateien der uebernommenen APPs behalten die Infineon-Lizenz.
 */
#ifndef ADC_VALUE_H
#define ADC_VALUE_H

#include <stdbool.h>
#include <stdint.h>

/** @brief Letzter gueltiger 12-Bit-Rohwert von P2.8, im Debugger sichtbar. */
extern volatile uint16_t ADC_Value;
/** @brief Gelernter oberer Messwert; Start 511, wie im Quellprojekt.
 * @details Hoehere Messwerte erweitern den Bereich bis maximal 4095.
 * Der Wert bleibt bis zum Neustart erhalten und darf im Debugger angepasst
 * werden. Nach einer Bereichserweiterung aendert sich die Zuordnung.
 */
extern volatile uint16_t ADC_MaxValue;
/** @brief Basis-Tastgrad in Hundertstel-Prozent: 0..10000 entspricht 0..100 %. */
extern volatile uint32_t PWM_BaseDutyCycle;

/** @brief Initialisiert ausschliesslich die P2.8-Messung ueber die DAVE-APPs.
 * @return true bei erfolgreicher Initialisierung; noch kein Messwertnachweis.
 * @note Einmal nach DAVE_Init aufrufen. Die APP startet die Dauermessung.
 */
bool ADCValue_Init(void);
/** @brief Liest einen frischen Messwert ohne auf dessen Fertigstellung zu warten.
 * @return true bei neuem Wert; false laesst die bisherigen Werte unveraendert.
 * @details Aktualisiert ADC_Value, ADC_MaxValue und PWM_BaseDutyCycle.
 */
bool ADCValue_Update(void);
/** @brief Skaliert einen Rohwert wie im Quellprojekt auf den PWM-Basiswert.
 * @param adc_value Rohwert, auf 0..4095 begrenzt.
 * @return Tastgrad 0..10000. Ein Maximalwert 0 wird gegen Division durch 0 geschuetzt.
 * @details Ein hoeherer Rohwert erweitert ADC_MaxValue automatisch. Rechnung
 * mit 32-Bit-Ganzzahlen: erst multiplizieren, dann teilen, ohne Gleitkomma.
 */
uint32_t ADC_ToDutyCycle(uint16_t adc_value);
#endif
