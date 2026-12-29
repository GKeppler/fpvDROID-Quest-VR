# fpvDROID Quest VR

Mit einer **Meta Quest 1** und einem kompatiblen USB-WLAN-Stick empfÃ¤ngst du analoges 5,8-GHz-FPV-Video direkt in der Brille. Dieser unabhÃ¤ngige Fork von [fpvDROID](https://github.com/Auburn/fpvDROID) wurde mit einem TP-Link-Stick (`2357:012d`) und einem NTSC-Sender auf Raceband 7 getestet.

[RC1 herunterladen](https://github.com/GKeppler/fpvDROID-Quest-VR/releases/tag/v1.3.1-quest1-rc1) Â· [English](README.md)

| Integriertes Testbild mit HUD | KanalmenÃ¼ |
| --- | --- |
| ![Testbild in beiden Augen](docs/quest/test-card.png) | ![Kanalauswahl auf R7](docs/quest/channel-menu.png) |

Beide Aufnahmen stammen direkt von der Quest 1. Striche im HUD bedeuten, dass kein Messwert vorlag.

## Was ist neu?

OpenXR zeigt das Video mit 960 Ã— 720 Pixeln vor beiden Augen. Die BildgrÃ¶ÃŸe lÃ¤sst sich unter **View â†’ Size** verÃ¤ndern. Der EmpfÃ¤nger arbeitet mit 20 MS/s, weil bei 40 MS/s im Test VerzÃ¶gerungen und Bildfehler auftraten. Das HUD zeigt Kanal, Signal-Rausch-Abstand insgesamt und pro Antenne sowie den Akkustand der Brille.

## Bedienung

Installiere die APK per SideQuest oder ADB. SchlieÃŸe den Stick direkt Ã¼ber USB-OTG an und starte **fpvDROID Quest VR R8** unter â€žUnbekannte Quellenâ€œ. BestÃ¤tige den USB-Zugriff bei Bedarf nach dem Wechsel auf USB 3 erneut. Voreingestellt ist R7 (5880 MHz).

- **MenÃ¼ Ã¶ffnen oder schlieÃŸen** â€“ Lauter und Leiser gleichzeitig 0,6 Sekunden halten oder die linke Controller-MenÃ¼taste drÃ¼cken.
- **AuswÃ¤hlen** â€“ rechter Stick und A oder bei aktivierter Handerkennung mit der rechten Hand zeigen und Daumen und Zeigefinger zusammenfÃ¼hren.
- **Im Livebild** â€“ A/B wechseln den Kanal, X sucht Sender und Y schaltet das HUD um.

Ã„ndere Einstellungen am Boden. Das MenÃ¼ verdeckt das Livebild. Handgesten allein Ã¶ffnen es nicht. Der experimentelle EmpfÃ¤nger kann ohne eigene Warnanzeige einfrieren.

## Latenz

In fÃ¼nf aufeinanderfolgenden Zehn-Sekunden-Fenstern betrug der Median vom Empfang bis zur GrafikÃ¼bergabe **6,7 bis 9,0 ms**. Die 95. Perzentile lagen bei 11,3 bis 18,2 ms. In anderen Fenstern traten Spitzen Ã¼ber 150 ms auf. Kamera und Display sind in diesen Werten nicht enthalten. [Messdaten](docs/quest/latency.csv)

[Quellcode bauen](docs/quest/build.md) Â· [Originalprojekt](README-upstream.md) Â· [OpenXR-Vorlage Kepyur](https://github.com/gilankpam/kepyur) Â· [Lizenz](LICENSE) Â· [Drittanbieter](THIRD_PARTY_NOTICES.md)
