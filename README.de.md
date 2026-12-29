# fpvDROID Quest VR

Mit einer **Meta Quest 1** und einem kompatiblen USB-WLAN-Stick empfängst du analoges 5,8-GHz-FPV-Video direkt in der Brille. Dieser unabhängige Fork von [fpvDROID](https://github.com/Auburn/fpvDROID) wurde mit einem TP-Link-Stick (`2357:012d`) und einem NTSC-Sender auf Raceband 7 getestet.

**Flugtest:** Ich habe die analoge Videoübertragung einer BETAFPV Air75 im Flug mit der Quest 1 getestet. Für mich ließ sich die Air75 mit dem Livebild sehr gut fliegen.

[**Download .apk**](https://github.com/GKeppler/fpvDROID-Quest-VR/releases/download/v1.3.1-quest1-rc1/fpvDROID-Quest-VR.apk) · [English](README.md)

![Analoges FPV-Livebild auf Raceband 7 mit Signal- und Akkuanzeige der Quest 1](docs/quest/live-r7.png)

## Warum dieser Fork?

Auf meiner Quest 1 war die normale fpvDROID-App zum Fliegen zu langsam. [Kepyur](https://github.com/gilankpam/kepyur) hatte bereits einen VR-Modus für die Quest 3 und 3S, lief bei mir aber auf der ersten Quest nicht. Dieser Fork behält den Analogempfänger von fpvDROID und passt die OpenXR-Ausgabe an die Quest 1 an.

**Schnell ins Menü:** Halte **Lauter und Leiser gleichzeitig 0,6 Sekunden** gedrückt, um die Einstellungen zu öffnen oder zu schließen. Das geht ohne Controller. Wenn du die Steuerknüppel mit Daumen und Zeigefinger greifst, öffnest du dabei nicht versehentlich das Menü.

| Kanalauswahl | Empfängereinstellungen |
| --- | --- |
| [![Raceband 7 auf 5880 MHz](docs/quest/channel.png)](docs/quest/channel.png) | [![Quest 1 mit 20 MS/s und Antennenkombination](docs/quest/signal.png)](docs/quest/signal.png) |

<details>
<summary>Bildgröße, Bildeinstellungen und Ansicht in der Brille</summary>

| Bildgröße und Seitenverhältnis | Bildeinstellungen |
| --- | --- |
| ![Bildgröße](docs/quest/view.png) | ![Bildeinstellungen](docs/quest/picture.png) |

![Integriertes Testbild in der Quest 1](docs/quest/test-card.png)

Die Menüaufnahmen stammen direkt aus der Quest 1 vor der Linsenverzerrung. Die Stereoaufnahme zeigt das integrierte Testbild.

</details>

## Was hat sich geändert?

- OpenXR zeigt das Video mit 960 × 720 Pixeln vor beiden Augen. Die Größe lässt sich unter **View → Size** einstellen.
- Die Abtastrate ist auf **20 MS/s** festgelegt. Bei 40 MS/s traten Verzögerungen und Bildfehler auf. Der Decoder gibt Bildstreifen sofort aus, ohne auf ein vollständiges Halbbild zu warten.
- Das einzeilige HUD zeigt Kanal, Signal-Rausch-Abstand insgesamt und pro Antenne sowie den Akkustand. Die App fragt die rechte Hand nur bei geöffnetem Menü ab.

## Bedienung

Installiere die APK per SideQuest oder ADB. Schließe den Stick direkt über USB-OTG an und starte **fpvDROID Quest VR R8** unter „Unbekannte Quellen“. Bestätige den USB-Zugriff bei Bedarf nach dem Wechsel auf USB 3 erneut. Voreingestellt ist R7 (5880 MHz).

- **Menü öffnen oder schließen** – Lauter und Leiser gleichzeitig 0,6 Sekunden halten oder die linke Controller-Menütaste drücken.
- **Auswählen** – rechter Stick und A oder bei aktivierter Handerkennung mit der rechten Hand zeigen und Daumen und Zeigefinger zusammenführen.
- **Im Livebild** – A/B wechseln den Kanal, X sucht Sender und Y schaltet das HUD um.

Ändere Einstellungen am Boden. Das Menü verdeckt das Livebild. Handgesten allein öffnen es nicht. Der experimentelle Empfänger kann ohne eigene Warnanzeige einfrieren.

## Latenz

In fünf aufeinanderfolgenden Zehn-Sekunden-Fenstern betrug der Median vom Empfang bis zur Grafikübergabe **6,7 bis 9,0 ms**. Die 95. Perzentile lagen bei 11,3 bis 18,2 ms. In anderen Fenstern traten Spitzen über 150 ms auf. Kamera und Display sind in diesen Werten nicht enthalten. [Messdaten](docs/quest/latency.csv)

[Quellcode bauen](docs/quest/build.md) · [Originalprojekt](README-upstream.md) · [OpenXR-Vorlage Kepyur](https://github.com/gilankpam/kepyur) · [Lizenz](LICENSE) · [Drittanbieter](THIRD_PARTY_NOTICES.md)
