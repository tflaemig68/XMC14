/**
 * @file main.c
 * @brief P2.8 analog einlesen und damit LED- und Luefter-PWM einstellen.
 *
 * @details
 * DAVE_Init() richtet die im DAVE-Projekt angelegten APPs ein. PWM_LED1
 * steuert P0.7, PWM_FAN steuert P0.5. Die DAVE-APP ADC_MEASUREMENT_0
 * misst ausschliesslich P2.8 ueber ihren einzigen Eingang Channel_A.
 * Es wird keine zusaetzliche Messsequenz in main.c eingerichtet.
 * Die interne Hardwarezuordnung uebernimmt DAVE. VDD ist die interne
 * Referenzspannung. Automatisch erzeugte APP-Dateien bleiben unveraendert.
 *
 * Anschluss eines Potentiometers am mit 3,3 V betriebenen Board:
 * - Die beiden aeusseren Anschluesse mit 3,3 V und GND verbinden.
 * - Den Schleifer mit P2.8 verbinden.
 * - Bei einer externen Signalquelle deren Masse mit Board-GND verbinden.
 * - P2.8 nur innerhalb des analogen Eingangsbereichs betreiben, hier 0..3,3 V.
 *
 * Der ADC liefert einen 10-Bit-Wert von 0 bis 1023. Die DAVE-PWM-APP
 * erwartet dagegen einen Tastgrad von 0 bis 10000 in Schritten von 0,01 %:
 * 0 = 0 %, 5000 = 50 %, 10000 = 100 %. Beide Ausgaenge erhalten denselben
 * Tastgrad. Die Wirkung am angeschlossenen Luefter haengt von seiner
 * Treiberschaltung ab; die Software invertiert den Tastgrad nicht.
 */

#include "DAVE.h"
#include "xmc_vadc.h"
#include "xmc_gpio.h"
#include <stdint.h>


/** @brief Groesster rechtsbuendig ausgerichteter 10-Bit-ADC-Wert der vorhandenen DAVE-APP. */
//#define ADC_MAX_VALUE          (511U) // wenn das Poti nicht ganz bis auf 3,3V reicht
/** @brief 100 % Tastgrad in der Einheit der DAVE-PWM-APP (0,01 %). */
#define PWM_MAX_DUTY_CYCLE     (10000U)

/** @brief Groesster rechtsbuendig ausgerichteter 10-Bit-ADC-Wert der vorhandenen DAVE-APP. */
volatile uint16_t ADC_MaxValue = 511; // wenn das Poti nicht ganz bis auf 3,3V reicht

/** @brief Letzter gueltiger ADC-Rohwert; im Debugger beobachtbar. */
volatile uint16_t ADC_Value = 0U;
/** @brief Zuletzt eingestellter Tastgrad in 0,01 %; im Debugger beobachtbar. */
volatile uint32_t PWM_DutyCycle = 0U;

/**
 * @brief Beide PWM-Pins im Fehlerfall auf einen festen Low-Pegel schalten.
 * @details Die GPIO-Konfiguration ersetzt die PWM-Pinfunktion. Danach bleibt
 * die Software hier stehen, damit ein Initialisierungsfehler erkennbar ist.
 * Dies beschreibt den elektrischen Pinpegel, nicht den Zustand eines
 * eventuell invertierenden externen Leistungstreibers.
 */
static void Application_StopOnError(void)
{
  XMC_GPIO_CONFIG_t pin_config = {0};
  pin_config.mode = XMC_GPIO_MODE_OUTPUT_PUSH_PULL;
  pin_config.output_level = XMC_GPIO_OUTPUT_LEVEL_LOW;
  XMC_GPIO_Init(XMC_GPIO_PORT0, 5U, &pin_config);
  XMC_GPIO_Init(XMC_GPIO_PORT0, 7U, &pin_config);

  while (1U)
  {
    /* Hier kann im Debugger ein Haltepunkt gesetzt werden. */
  }
}

/**
 * @brief Den gemeinsamen Tastgrad ueber die beiden DAVE-PWM-APPs setzen.
 * @param duty_cycle Tastgrad von 0 bis 10000 (0..100 %).
 * @details Die CCU4-Hardware erzeugt die PWM selbststaendig. Der Aufruf
 * aendert nur das Puls-Pausen-Verhaeltnis, nicht die konfigurierte Frequenz.
 */
static void PWM_SetBothDutyCycles(uint32_t duty_cycle)
{
  PWM_STATUS_t led_status = PWM_SetDutyCycle(&PWM_LED1, duty_cycle);
  PWM_STATUS_t fan_status = PWM_SetDutyCycle(&PWM_FAN, duty_cycle);

  if ((led_status != PWM_STATUS_SUCCESS) ||
      (fan_status != PWM_STATUS_SUCCESS))
  {
    Application_StopOnError();
  }
  PWM_DutyCycle = duty_cycle;
}

/**
 * @brief Einen ADC-Rohwert auf den DAVE-PWM-Tastgrad umrechnen.
 * @param adc_value ADC-Rohwert; Werte oberhalb von 1023 werden begrenzt.
 * @return Tastgrad 0..10000, auf den naechsten ganzen Schritt gerundet.
 * @details Die Rechnung erfolgt mit 32-Bit-Ganzzahlen. Dadurch laeuft das
 * Produkt nicht wie bei einer 16-Bit-Rechnung ueber und es sind keine
 * Gleitkommaoperationen erforderlich. Erst multiplizieren, dann dividieren,
 * damit die Nachkommastellen nicht schon am Anfang verloren gehen.
 */
static uint32_t ADC_ToDutyCycle(uint16_t adc_value)
{
  if (adc_value > ADC_MaxValue)
  {
    ADC_MaxValue = adc_value;
  }
  uint32_t DutyCycle = (uint32_t)(adc_value * PWM_MAX_DUTY_CYCLE)/ADC_MaxValue;
  return (DutyCycle);

  //return (((uint32_t)adc_value * PWM_MAX_DUTY_CYCLE) +(ADC_MAX_VALUE / 2U)) / ADC_MAX_VALUE;

}

/**
 * @brief Programmeinstieg: DAVE starten, nur P2.8 messen und beide PWM nachfuehren.
 * @return Diese Funktion kehrt im normalen Betrieb nicht zurueck.
 * @details Die Endlosschleife verwendet Polling: Sie prueft das Valid-Flag
 * des Ergebnisregisters. Nur ein frischer Messwert wird verarbeitet. Die
 * PWM-Hardware laeuft unabhaengig von dieser Schleife weiter. Ein neuer
 * Tastgrad wird nur geschrieben, wenn er sich tatsaechlich geaendert hat.
 */
int main(void)
{
  if (DAVE_Init() != DAVE_STATUS_SUCCESS)
  {
    Application_StopOnError();
  }

  /* Die Startwerte aus den PWM-APPs durch einen gemeinsamen Wert ersetzen. */
  // PWM_SetBothDutyCycles(0U);
  /* DAVE_Init hat bereits den einzigen Messeingang Channel_A = P2.8
   * eingerichtet und die fortlaufende Wandlung gestartet. Keine zweite
   * ADC-Initialisierung und keine weitere Messsequenz hinzufuegen.
   * Der digitale Eingangspuffer wird nur an P2.8 abgeschaltet. */
  XMC_GPIO_DisableDigitalInput(XMC_GPIO_PORT2, 8U);
  PWM_Start(&PWM_LED1);

  while (1U)
  {
    /* Genau einmal lesen: Der Registerzugriff loescht das Valid-Flag.
     * Die DAVE-APP liefert Messwert UND Gueltigkeitskennzeichen. */
    uint32_t result = ADC_MEASUREMENT_GetDetailedResult(&ADC_MEASUREMENT_Channel_A);
    if ((result & VADC_G_RES_VF_Msk) != 0U)
    {
      uint32_t duty_cycle;
      ADC_Value = (uint16_t)((result & VADC_G_RES_RESULT_Msk) >>
                             VADC_G_RES_RESULT_Pos);
      duty_cycle = ADC_ToDutyCycle(ADC_Value);
      if (duty_cycle != PWM_DutyCycle)
      {
        PWM_SetBothDutyCycles(duty_cycle);
      }
    }
  }
}



