# Home Assistant und die beiden Fernseher

## 1. Den Shelly aufnehmen

Unter **Einstellungen → Geräte & Dienste** die entdeckte ESPHome-Integration **Klingel PM** bestätigen oder ESPHome mit dem Hostnamen des Geräts und Port 6053 hinzufügen. Den Wert von `gong_api_key` aus den ESPHome-Secrets als Verschlüsselungsschlüssel eintragen. Im Testsystem legte HA 21 Entitäten an.

| Entität im Beispiel | Bedeutung |
|---|---|
| `binary_sensor.klingel_pm_klingeltaster` | Meldet pro erkanntem Druck einen einsekündigen Impuls |
| `binary_sensor.klingel_pm_erkennung_bereit` | Zeigt an, ob die Kalibrierung abgeschlossen ist |
| `sensor.klingel_pm_klingelimpulse_seit_start` | Zählt die erkannten Impulse bis zum Neustart |
| `sensor.klingel_pm_fast_rms_leserate` | Gültige FAST-Lesevorgänge pro Sekunde |
| `sensor.klingel_pm_i_wave_leserate` | Gültige WAVE-Lesevorgänge pro Sekunde |
| `number.klingel_pm_auslosefaktor` | Einstellbare Schwelle, anfangs 1,35 |

Die tatsächlichen Entitäts-IDs im eigenen System prüfen. Das Gerät benötigt keine Berechtigung, selbst HA-Aktionen aufzurufen. Die Automation läuft in Home Assistant.

## 2. Livebild und Fernseher vorbereiten

Die Beispielinstallation verwendet eine UniFi-Protect-Haustürkamera. Der Kameraproxy von HA liefert das Livebild an die Clients. Für den Samsung muss der Stream über den angegebenen MJPEG-Pfad abrufbar sein. Zuerst die Kamera in HA prüfen, danach die beiden Clients separat.

### Philips mit Android TV

[HA Video Toast TV](https://github.com/vessosa/ha-video-toast-tv) auf dem TV einrichten, die Einblendung über anderen Apps erlauben und den Hintergrunddienst starten. Die App verbindet sich mit HA. Für dieses Gerät ein eigenes Token mit möglichst geringen Rechten verwenden und nur am Gerät hinterlegen.

Die getestete lokale Variante basiert auf [diesem Stand](https://github.com/vessosa/ha-video-toast-tv/tree/13a87d6edd61150aed22cc3c8cfb753336aea874). Sie verarbeitet das Ereignis `ha_tv_toast` mit dem Ziel `wohnzimmer`. Die App-Version vor Ort muss zu den Feldern der Automation passen. Die angepasste APK ist hier nicht enthalten. Die Anzeige über HDMI wurde am Philips separat mit einer Shield geprüft.

### Samsung mit Tizen

[Tizen Notifier](https://github.com/busycursor/tizen-notifier) entsprechend der Gerätedokumentation installieren. Die Adressen der anfragenden HA-Instanz und des Kameraproxys in der App erlauben. Die Samsung-App muss von HA über TCP 9123 erreichbar sein. Der TV muss seinerseits die Kamera-URL auf dem HA-Server erreichen können. Bei getrennten Netzen beide Richtungen gezielt prüfen.

Die laufende Installation ruft `script.tizen_notify` mit `tv` und `payload` auf. Ein zusätzliches Skript prüft zuerst den Endpunkt `/health`. Falls die App auf dem eingeschalteten Fernseher fehlt, startet ein lokaler Dienst sie über die Tizen-Entwicklerverbindung. Dieser optionale Startdienst ist installationsspezifisch.

Für einen **bereits laufenden** Notifier gibt es ein [vereinfachtes HA-Paket](../home-assistant/tizen-package.yaml) mit demselben Aufruf für das Livebild. Dieses Beispiel ersetzt weder die App-Installation noch den Startdienst. Es wurde statisch geprüft. Der Test am TV verwendete das vorhandene Skript.

- Bei vorhandenem `script.tizen_notify` das Paket weglassen.
- Andernfalls `tv.example.invalid` ersetzen, die Datei als [HA-Paket](https://www.home-assistant.io/docs/configuration/packages/) einbinden und `klingel_tv_authorization` in den **HA-Secrets** mit dem vollständigen Wert `Bearer <TV-Token>` setzen. Die Datei enthält ausschließlich Verweise auf Zugangsdaten.
- Die Konfiguration prüfen und die geänderten Integrationen laden. Den lokalen HTTP-Endpunkt nur im vertrauenswürdigen Netz betreiben. Der Authorization-Header ist bei HTTP im Klartext unterwegs.

## 3. Automation übernehmen

[automation.yaml](../home-assistant/automation.yaml) enthält die Konfiguration einer einzelnen Automation für den HA-YAML-Editor. Die interne ID wurde entfernt. Wird die Automation bereits betrieben, die bestehende bearbeiten, damit das Livebild nicht doppelt ausgelöst wird.

| Beispiel | Anpassen |
|---|---|
| `binary_sensor.klingel_pm_klingeltaster` | Binärsensor der neuen ESPHome-Integration |
| `media_player.fernseher_im_wohnzimmer` | Stromzustand des Philips |
| `media_player.samsung_tv` | Stromzustand des Samsung |
| `camera.haustuer_tizen_live` | An allen drei Stellen durch die lokale Kamera ersetzen, auch im URL-Pfad und in `state_attr` |
| `https://ha.example.invalid` | Vom Samsung erreichbare HA-Basisadresse ohne abschließenden Schrägstrich, bei Bedarf mit Port |
| `wohnzimmer`, `schlafzimmer` | Zielnamen in TV-App und Skript abgleichen |

Die Kamera-Zugriffsadresse entsteht zur Laufzeit. Den Kameratoken niemals fest eintragen. Gerenderte URLs können in Ablaufprotokollen auftauchen. Solche Protokolle vor dem Teilen bereinigen.

Die Automation verwendet zwei Auslöser. Ein Wechsel des Klingeltasters von `off` auf `on` erfasst das physische Klingeln. Eine Rückkehr aus `unknown` oder `unavailable` löst nichts aus. Das lokale Ereignis `haustuer_klingeln` dient als unabhängiger Test. Ein zusätzlicher Ereignissender für denselben Tastendruck würde die Anzeige doppelt anfordern.

Beide Zweige prüfen parallel `media_player.is_on`. Es gibt keinen Einschaltbefehl. Die feste Kennung pro TV ermöglicht das Ersetzen einer laufenden Meldung. Die Einblendung dauert 25 Sekunden. Der Modus `single` überspringt weitere Auslöser, solange ein vorheriger Automationslauf noch arbeitet, etwa beim Start der Samsung-App.

## 4. Test ohne Klingeln

In den HA-Entwicklerwerkzeugen unter **Ereignisse** das Ereignis `haustuer_klingeln` mit leeren Ereignisdaten `{}` auslösen. Dies zeigt ein echtes Kamerabild auf eingeschalteten Geräten und lässt den Zähler des Shelly unverändert. Im Ablaufprotokoll der Automation die beiden Bedingungen und die ausgeführten Aktionen prüfen.

| Philips | Samsung | Erwartung |
|---|---|---|
| Aus | Aus | Keine Einblendung, beide bleiben aus |
| An | Aus | Nur `ha_tv_toast` |
| Aus | An | Nur `script.tizen_notify` |
| An | An | Beide Zweige senden das Livebild |

Zum Abschlusstest einmal real klingeln und die drei Stationen prüfen. Der Zähler erhöht sich um eins, im Ablaufprotokoll steht der Trigger `klingeltaster` und auf jedem eingeschalteten Bildschirm erscheint ein bewegtes Bild. Eine positive Antwort der App bestätigt allein den Empfang der Anfrage.

Für die Rücknahme nur den Zustandsauslöser entfernen, wenn das Testereignis erhalten bleiben soll. Alternativ die Automation deaktivieren. Den alten Shelly-Eintrag erst nach Prüfung weiterer Abhängigkeiten entfernen.
