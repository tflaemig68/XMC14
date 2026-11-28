> Aktuelles CAN-Protokoll: [CAN_Spezifikation.md](CAN_Spezifikation.md).
> TX: 0x100 + Gruppe; ohne Gruppe kein Senden. UART-Sollwert 0 waehlt CAN als Quelle.

# Hoehenregelung TOF_PID_PWM

## Analoger PWM-Basiswert ab Firmware 1.0.6

P2.8 liefert den PWM-Basiswert: `PWM = Basis + PID-Korrektur`, begrenzt
auf 0..100 %. Die aus ADC_PMW_FAN kopierten DAVE-APPs liegen unter
Libraries/ADC und werden einmal explizit nach DAVE_Init initialisiert.
Gemessen wird ausschliesslich P2.8 mit 12 Bit und interner VDD-Referenz.
Potentiometer zwischen 3,3 V und GND anschliessen, Schleifer an P2.8.

ADC_Value ist der Rohwert, PWM_BaseDutyCycle der Basiswert in 0,01 %.
Wie im aktuellen Quellprojekt startet ADC_MaxValue mit 511 und erweitert
sich automatisch, sobald ein hoeherer Wert gemessen wird (maximal 4095).
Die Maximalwertnachfuehrung bleibt bis zum Neustart erhalten. Deshalb kann
sich die Zuordnung nach erstmaligem Weiterdrehen des Potentiometers aendern.

Der PID liefert eine auch negative Korrektur mit Grenzen -Basis..100-Basis.
Damit beruecksichtigt Anti-Windup die Grenzen des gesamten PWM-Ausgangs.
Der Basiswertwechsel setzt I nicht zurueck; KI=0 behaelt seine Resetfunktion.
Ohne ersten ADC-Wert oder bei Messwertalter ab 250 ms bleibt die gesamte
PWM aus. Die vorhandenen TOF- und Sollwertfreigaben gelten weiterhin.

In der OLED-Textansicht steht neben der Hoehe beispielsweise
`150mm B: 75%`; B bezeichnet die Basis-PWM in ganzen Prozent. Die separate
PWM-Anzeige sowie UART und CAN melden weiterhin den gesamten Stellwert.
Die letzte OLED-Zeile zeigt V1.0.6. Die Oszilloskopansicht bleibt erhalten.

Tests/validate_adc_base.py prueft den echten ARM-Code mit 4096 Rohwerten,
Bereichsnachfuehrung, Valid-Flag, positiver/negativer PID-Korrektur,
Ausgangsgrenzen, I-Erhalt und Anti-Windup. Die physische ADC-Messung und
OLED-Anzeige muessen am Board geprueft werden.


PID.c/PID.h basieren auf Libraries/regler.c.demo von Prof Flaemig,
V2.1 (Aug. 2025), Lizenz CC BY-NC-SA 4.0. Die unbenutzten Filter und
Funktionszeiger der Vorlage wurden nicht uebernommen.

Hoehe bezeichnet den geglaetteten TOF-Abstand in mm. Laut Aufbau nimmt dieser
mit hoeherer PWM zu. Deshalb gilt Fehler = Sollwert - Istwert.
TOF_Setpoint_mm in main.c ist der Sollwert; Startwert 300 mm, ueber das
UART-Parameterprotokoll im Bereich 0..300 mm einstellbar.
Die UART- und CAN-Datenformate bleiben erhalten. Die Textansicht zeigt
Sollwert und PWM. Die Oszilloskopansicht erscheint nur bei gueltigen Daten
und hoechstens 10 mm Abweichung zwischen Sollwert und geglaettetem Istwert.

In main.c: HEIGHT_PID_KP=0.333333 Prozent/mm, KI=0.1 Prozent/(mm*s),
KD=0.02 Prozent*s/mm. Dies sind ungetestete Startparameter, keine am Aufbau
abgestimmte Einstellung. Der Regler ersetzt die bisherige lineare Kennlinie.
Bei der Inbetriebnahme zuerst mit KI=KD=0 den P-Anteil abstimmen, dann I
und bei Bedarf D schrittweise ergaenzen. Ein dauerhaft erreichbarer Sollwert
und die benoetigte Halteleistung haengen vom realen Geblaeseaufbau ab.

Regelschritte erfolgen fruehestens alle 50 ms und nur mit neuer Messung.
Die tatsaechlich verstrichene Zeit wird als TA in Sekunden verwendet.
ISUM speichert seit der Laufzeitoptimierung direkt den mit KI gewichteten
I-Stellwert in Prozent; derivative enthaelt den gewichteten D-Stellwert.
Der D-Anteil wird mit einer Zeitkonstante von 0.1 s gefiltert.
Ausgangsbegrenzung 0..100 Prozent, bedingte Integration gegen Windup.
Bei reinem Sollwertwechsel bleibt der I-Anteil erhalten; nur das D-Gedaechtnis
wird zur Vermeidung eines Sollwertsprung-Impulses geloescht.
CAN und UART melden den auf ganze Prozent gerundeten PWM-Wert.

Bei Sensorfehler, Reichweitenfehler, Messwertalter ab 250 ms oder einer
Regelpause ueber 500 ms: PWM=0 und Neustart des D-Verlaufs.
Der I-Stellwert wird dabei gehalten, ohne weitere Integration. Blockierende Buszugriffe
koennen die Reaktionszeit verlaengern; dies ist keine Hardwareabschaltung.
DAVE ist weiterhin auf 50 Prozent Start-PWM konfiguriert. main setzt direkt
nach erfolgreichem DAVE_Init 0 Prozent. Ein kurzer Startimpuls ist moeglich;
fuer impulsfreien Start in der DAVE PWM_0-APP den Anfangstastgrad auf 0 setzen
und den Code neu generieren. Bei fehlgeschlagenem DAVE_Init bleibt der
bestehende Fehlerhalt aktiv; der Ausgangszustand ist dann nicht garantiert.

Softwaretests pruefen PID-Rechnung, Zeitbezug, Saettigung/Anti-Windup,
D-Filter, Reset und ungueltige Eingaben mit dem kompilierten ARM-Code.
Ein Test am Board und die Abstimmung der Regelstrecke stehen aus.

UART kann ausserdem KP/KI/KD mit Aufloesung 0,01 gemeinsam mit Gruppe und
Sollwert setzen. Gruppe ist nur Kennzeichnung. Siehe UART_Spezifikation.md.

Stand 27.11.2026: Alle Parameteraenderungen erhalten den I-Stellwert in Prozent.
KI=0 setzt ihn sofort auf 0, auch ohne folgenden Regelschritt. Ein neuer KI-Wert
ungleich 0 beeinflusst nur den kuenftigen I-Zuwachs und skaliert den bisherigen
Stellwert nicht um. Gruppen-/Quellenwechsel und Regelpausen halten I ebenfalls;
die PWM-Abschaltung bei fehlenden/ungueltigen Messungen bleibt wirksam.
Ein verwerfbarer Rechenschritt (ungueltiges KP/TA, Eingang oder neuer
Rechenueberlauf) setzt nur den Ausgang auf 0 und haelt einen endlichen I-Wert.
Programmstart, ausdruecklicher PIDclear oder ein bereits beschaedigter
NaN-/Unendlich-I-Zustand bleiben vollstaendige Initialisierungs-/Schutzresets.

Laufzeitoptimierung und Vergleich: [PID_Optimierung.md](PID_Optimierung.md).
KI*TA, KD/TA und D-Filterkoeffizient werden zwischengespeichert; bei KD=0
entfaellt die D-Rechnung. ISUM und derivative sind jetzt direkt Stellwertanteile.

## Nachpruefung von PID.c am 27.11.2026

PIDrun ruft bei ungueltigen Eingaben, Parametern oder neuen Rechenueberlaeufen
nicht mehr PIDclear auf. PIDrejectStep verwirft nur den aktuellen Schritt,
setzt die Ausgabe auf 0 und startet D neu. Ein endlicher bisheriger I-Wert
bleibt erhalten; nach gueltigen Daten wird von diesem Wert aus weitergerechnet.
KI=0 loescht I vor den Parameter-/Zeitpruefungen. Nur ein gespeichertes ISUM,
das selbst schon NaN oder Unendlich ist, muss als unbrauchbar auf 0 gesetzt werden.

Direkte gueltige KP-Wechsel konnten im vorliegenden Stand nicht als Reset
reproduziert werden. Die zuvor noch vorhandenen Fehlerresets sind entfernt.
Tests bauen I=25 Prozent auf und wechseln KP wiederholt im direkten PID-Aufruf
und ueber das echte 13-Byte-UART-Telegramm samt CRC-Parser. Der I-Stellwert
bleibt erhalten. Auch TA=0, KP=NaN, Eingabefehler und Rechenueberlauf werden
mit gehaltenem I und anschliessender Erholung getestet.

Debuggerdiagnose:

- height_pid.ISUM: I-Stellwert in Prozent, kein erneutes Multiplizieren mit KI.
- height_pid.status: Ergebnis des letzten PID-Aufrufs.
- height_pid.last_fault: Letzte Fehlerursache, bleibt nach erfolgreicher Erholung stehen.
- height_pid.fault_count: Anzahl abgewiesener Schritte seit PIDinit.
- uart_ki_zero_count: Anzahl angenommener UART-Parametertelegramme mit KI=0.

Statuswerte: 0=OK, 1=ungueltiger Eingang, 2=ungueltige Parameter/Zeit,
3=neuer Rechenueberlauf, 4=gespeicherter I-Zustand selbst ungueltig.
Steigt uart_ki_zero_count beim KP-Editieren, hat die PC-Anwendung auch KI=0
uebertragen. Ein normaler KP-Wechsel bei KI ungleich 0 erhoeht ihn nicht.
Die UART-Telemetrie uebertraegt weiterhin den gesamten PWM-Stellwert, nicht I
separat. Ein P-Anteil-/PWM-Sprung beweist daher keinen Integratorreset.

## Firmwareversion und Ansichtswechsel (27.11.2026)

FIRMWARE_VERSION am Beginn der main.c lautet 1.0.0. Die letzte OLED-Zeile
zeigt dauerhaft V1.0.0, auch waehrend Initialisierung und Oszilloskopausgabe.
Im Oszimodus folgen rechts daneben Messintervall und Y-Maximum. Der Titel
mit Gruppe bleibt auf Seiten 0/1, der Plot auf Seiten 2..6 (128 x 40 Pixel).
Die bisherige Laufzeitanzeige wird durch die Versionszeile ersetzt.

Umschalten zur Grafik erst bei |Soll-Ist| <= 10 mm, inklusive der Grenzen.
Verwendet wird der geglaettete Regler-Istwert; geplottet bleibt der Rohwert.
Bei groesserer Abweichung, fehlender CAN-Anfangsvorgabe oder ungueltigen/
veralteten Messungen geht die Anzeige zur Textansicht zurueck. Kein Latch,
keine Hysterese. Die Grafikskala bleibt 0..300 mm und begrenzt groessere Rohwerte.
Die Anzeigeaenderung greift nicht in den I-Anteil ein.
