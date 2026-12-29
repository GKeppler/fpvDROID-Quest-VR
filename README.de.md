# fpvDROID Quest VR

Mit einer **Meta Quest 1** und einem kompatiblen USB-WLAN-Stick empfängst du analoges 5,8-GHz-FPV-Video direkt in der Brille. Dieser unabhängige Fork von [fpvDROID](https://github.com/Auburn/fpvDROID) wurde mit einem TP-Link-Stick (`2357:012d`) und einem NTSC-Sender auf Raceband 7 getestet.

[RC1 herunterladen](https://github.com/GKeppler/fpvDROID-Quest-VR/releases/tag/v1.3.1-quest1-rc1) · [English](README.md)

| Integriertes Testbild mit HUD | Kanalmenü |
| --- | --- |
| ![Testbild in beiden Augen](docs/quest/test-card.png) | ![Kanalauswahl auf R7](docs/quest/channel-menu.png) |

Beide Aufnahmen stammen direkt von der Quest 1. Striche im HUD bedeuten, dass kein Messwert vorlag.

## Was ist neu?

OpenXR zeigt das Video mit 960 × 720 Pixeln vor beiden Augen. Die Bildgröße lässt sich unter **View → Size** verändern. Der Empfänger arbeitet mit 20 MS/s, weil bei 40 MS/s im Test Verzögerungen und Bildfehler auftraten. Das HUD zeigt Kanal, Signal-Rausch-Abstand insgesamt und pro Antenne sowie den Akkustand der Brille.

## Bedienung

Installiere die APK per SideQuest oder ADB. Schließe den Stick direkt über USB-OTG an und starte **fpvDROID Quest VR R8** unter „Unbekannte Quellen“. Bestätige den USB-Zugriff bei Bedarf nach dem Wechsel auf USB 3 erneut. Voreingestellt ist R7 (5880 MHz).

- **Menü öffnen oder schließen** – Lauter und Leiser gleichzeitig 0,6 Sekunden halten oder die linke Controller-Menütaste drücken.
- **Auswählen** – rechter Stick und A oder bei aktivierter Handerkennung mit der rechten Hand zeigen und Daumen und Zeigefinger zusammenführen.
- **Im Livebild** – A/B wechseln den Kanal, X sucht Sender und Y schaltet das HUD um.

Ändere Einstellungen am Boden. Das Menü verdeckt das Livebild. Handgesten allein öffnen es nicht. Der experimentelle Empfänger kann ohne eigene Warnanzeige einfrieren.

## Latenz

In fünf aufeinanderfolgenden Zehn-Sekunden-Fenstern betrug der Median vom Empfang bis zur Grafikübergabe **6,7 bis 9,0 ms**. Die 95. Perzentile lagen bei 11,3 bis 18,2 ms. In anderen Fenstern traten Spitzen über 150 ms auf. Kamera und Display sind in diesen Werten nicht enthalten. [Messdaten](docs/quest/latency.csv)

[Quellcode bauen](docs/quest/build.md) · [Originalprojekt](README-upstream.md) · [OpenXR-Vorlage Kepyur](https://github.com/gilankpam/kepyur) · [Lizenz](LICENSE) · [Drittanbieter](THIRD_PARTY_NOTICES.md)
