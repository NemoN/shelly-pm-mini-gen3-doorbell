# Klingelimpulse erkennen und prüfen

## Messergebnisse am Gong

Die normalen Leistungsmeldungen des Shelly erfassten bei kurzen Tastendrücken nur vereinzelt einen deutlichen Ausschlag. Der [eigene Treiber](../components/gong_meter/gong_meter.cpp) liest zwei Stromregister des BL0942 direkt aus. Die Entscheidung fällt auf dem ESP32-C3, bevor ein Zustandswechsel an HA gesendet wird.

| Versuch | Hörbare Klingler | Getrennte Meldungen |
|---|---:|---:|
| Ungefähr eine Sekunde drücken | 3 | 3 |
| Möglichst kurz antippen | 10 | 10 |
| **Gesamt** | **13** | **13** |

Der Zähler stieg von 0 auf 13. Im Versuch gab es keine Doppelauslösung und keinen neuen UART-Fehler. Bei den kurzen Versuchen lagen zwischen den Meldungen etwa 3,5 bis 4,8 Sekunden. Die tatsächliche Druckdauer wurde nicht gemessen. Die einsekündige Meldedauer ist in der Firmware vorgegeben.

Über 82 Diagnoseintervalle lagen die Mittelwerte bei rund 94,4 FAST- und 514,5 WAVE-Lesungen pro Sekunde. Die Zahlen beziehen sich auf erfolgreiche Registerabfragen. Ein 15-Sekunden-Mitschnitt ist eine zusätzliche Stichprobe, die Auswertung läuft auch zwischen den Mitschnitten weiter.

**Was der Test belegt.** Die 13 realen Versuche wurden über die ESPHome-API beobachtet. Die TV-Zweige wurden separat mit dem Testereignis geprüft. Einmal war nur der Philips eingeschaltet, einmal nur der Samsung. HA übersprang jeweils den ausgeschalteten Fernseher. Die vollständige Kette mit echtem Tastendruck und beiden gleichzeitig eingeschalteten Fernsehern ist noch offen.

## Auswertung im Gerät

1. **Messchip verbinden.** Der Treiber sucht die laufende Baudrate, liest MODE zweimal, konfiguriert 38.400 Baud und prüft die Register erneut. Er verwirft Antworten mit ungültiger Länge oder Prüfsumme.
2. **Strom erfassen.** `I_FAST_RMS` akkumuliert über eine halbe Netzperiode, bei 50 Hz also 10 ms. Der Treiber liest `I_WAVE` in den Zwischenräumen als vorzeichenbehafteten 20-Bit-Wert. Bei 8N1 beansprucht eine vollständige Abfrage sechs Bytes oder 60 Bit. Die theoretische Obergrenze beträgt 640 Einzelabfragen pro Sekunde.
3. **Ausreißer filtern.** Für jedes 50-ms-Fenster zählt pro Kanal der zweithöchste Wert, bei WAVE der Betrag. Ein verwertbares Fenster braucht mindestens zwei FAST- und drei WAVE-Werte.
4. **Ruhe lernen.** Mindestens 20 Sekunden und 250 gültige Fenster liefern die Ruhewerte. Der [Detektor](../components/gong_meter/meter_core.h) verwendet je Kanal das 99. Perzentil. Ein praktisch leerer Messkanal verhindert das Scharfschalten.
5. **Klingeln erkennen.** Beide Kanäle müssen mindestens das 1,08-Fache ihres Ruhewerts erreichen. Einer muss zusätzlich den Auslösefaktor erreichen, standardmäßig 1,35. Ein einzelner starker Kanal reicht nicht aus.
6. **Mehrfachzählung vermeiden.** Der Binärsensor bleibt eine Sekunde aktiv. Erst nach mindestens 1,5 Sekunden und sechs ruhigen Fenstern kann ein weiterer Druck gezählt werden.

Der [Hersteller des BL0942](https://www.belling.com.cn/media/file_object/bel_product/BL0942/datasheet/BL0942_V1.1_en.pdf) nennt in Abschnitt 2.1 eine interne Wellenformrate von etwa 7,8 kS/s und weist in Abschnitt 2.6 auf Fehler bei kleinen FAST-Signalen hin. Die gemessenen Raten und der Auslösefaktor sind Erfahrungswerte für einen einzelnen Trafo.

## Wiederholbarer Praxistest

- **Ruhewert neu lernen** drücken und den Gong für mindestens 20 Sekunden in Ruhe lassen. Auf **Erkennung bereit** warten und den Anfangszähler notieren.
- Drei lange, drei normale und zehn kurze Tastendrücke mit mindestens fünf Sekunden Pause durchführen. Nur hörbare Anschläge als Referenz zählen. Die Schaltmeldungen einzeln mit dem Zähler abgleichen.
- Bei einem verpassten Impuls das ESPHome-Protokoll öffnen, **Klingeltest 15 s** starten und innerhalb der nächsten zwölf Sekunden einmal klingeln. Nach Ende der Messung erscheinen Zeilen mit `TEST`. Jede Fünfergruppe enthält Endzeit in Millisekunden, FAST, WAVE-Betrag sowie die beiden Anzahlen gültiger Lesungen. FAST und WAVE sind jeweils die zweithöchsten Werte.
- **Rohdaten ins Protokoll** gibt die letzten bis zu 512 Werte vor dem Knopfdruck aus. Die Ausgabe enthält Mikrosekunden ab Beginn, Kanal F oder W und Rohwert.
- Eine Ruheaufnahme vergleichen. Steigt nur ein Kanal, hilft eine kleinere Schwelle allein nicht. Nach Änderungen eine zweite Serie durchführen und eine längere Ruhephase auf falsche Auslösungen beobachten.

## Softwaretests

`./tests/run.sh` prüft die Signalauswertung und den echten UART-Treiber mit einem simulierten Messchip. Die Tests umfassen 50 synthetische 100-ms-Impulse in verschiedenen Zeitlagen, einen Impuls unter der Schwelle, Störungen, Dauerbetätigung, Prüfsummenfehler, Verbindungsabbruch und Wiederanlauf. Die Simulation ist unabhängig von der Zählung am Gong.
