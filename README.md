# fpvDROID Quest VR

**Analog 5.8 GHz FPV on the original Meta Quest.** This independent fork of [Auburn/fpvDROID](https://github.com/Auburn/fpvDROID) turns a compatible USB Wi-Fi adapter into an analog video receiver. It was tested on a Quest 1 with a TP-Link adapter (USB ID `2357:012d`) and an NTSC transmitter on Raceband 7.

[Download RC1](https://github.com/GKeppler/fpvDROID-Quest-VR/releases/tag/v1.3.1-quest1-rc1) Â· [Deutsch](README.de.md) Â· [Build from source](docs/quest/build.md)

| Video and signal HUD | Channel selection |
| --- | --- |
| ![Quest 1 stereo capture of the built-in grid test card and HUD](docs/quest/test-card.png) | ![Quest 1 stereo capture of the channel menu with R7 selected](docs/quest/channel-menu.png) |

Both screenshots came directly from the headset. The grid is a test card. Dashes indicate that no signal measurement was available.

## What changed

- Native OpenXR places a 960 Ã— 720 video surface in front of both eyes. Adjust the virtual size under **View â†’ Size**.
- The receiver runs at 20 MS/s. On our Quest 1, 40 MS/s produced stalls and visible distortion.
- The single-line HUD shows channel, output SNR, antenna A/B SNR and headset battery. The original analog filters and antenna combining remain available.

## Quick start

Sideload the RC1 APK, connect the adapter directly over USB OTG and start **fpvDROID Quest VR R8** from Unknown Sources. Grant USB access again if the adapter reconnects in USB 3 mode. Select the transmitter channel. A fresh install starts on R7 (5880 MHz).

| Action | Control |
| --- | --- |
| Open or close settings | Hold both headset volume buttons together for 0.6 s, or press the left controller menu button |
| Point and select in settings | Right stick and A, or move your right hand and pinch if hand tracking is enabled |
| Step through channels | A / B while viewing video |
| Scan / toggle HUD | X / Y respectively |

**Change settings on the ground.** The panel covers the video. A hand gesture alone cannot open it. This experimental receiver can stall or freeze without a dedicated warning.

## Latency

In five consecutive 10-second windows on Quest 1, median delay from receiver samples to graphics handoff ranged from **6.7 to 9.0 ms**. The 95th percentiles ranged from 11.3 to 18.2 ms. Other windows showed spikes above 150 ms. These measurements exclude camera and headset display delay. [Window data](docs/quest/latency.csv)

## Credits

Based on [fpvDROID](https://github.com/Auburn/fpvDROID/tree/290677b474daee12f876eb8df64e5540a8ed45b1) with OpenXR code adapted from [Kepyur](https://github.com/gilankpam/kepyur/tree/9b85f6d4c422141aa76888e7c6abd0fe097bfde8). See the [original README](README-upstream.md), [GPL v2 license](LICENSE) and [third-party notices](THIRD_PARTY_NOTICES.md).
