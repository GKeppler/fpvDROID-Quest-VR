# fpvDROID Quest VR

**Analog 5.8 GHz FPV on the original Meta Quest.** This independent fork of [Auburn/fpvDROID](https://github.com/Auburn/fpvDROID) turns a compatible USB Wi-Fi adapter into an analog video receiver. It was tested on a Quest 1 with a TP-Link adapter (USB ID `2357:012d`) and an NTSC transmitter on Raceband 7.

**Flight test:** I flew a BETAFPV Air75 using its analog video feed on the Quest 1. In my experience, the video felt responsive enough to fly very comfortably.

[**Download .apk**](https://github.com/GKeppler/fpvDROID-Quest-VR/releases/download/v1.3.1-quest1-rc1/fpvDROID-Quest-VR.apk) · [Deutsch](README.de.md) · [Build from source](docs/quest/build.md)

![Live analog FPV video on Raceband 7 with the Quest 1 signal and battery HUD](docs/quest/live-r7.png)

## Why this fork?

On my Quest 1, the standard fpvDROID app was too slow for flying. [Kepyur](https://github.com/gilankpam/kepyur) already had a VR mode for Quest 3 and 3S, but I couldn't get it running on the original Quest. This fork keeps fpvDROID's analog receiver and adapts the OpenXR video path to Quest 1.

**Quick menu access:** Hold **Volume + and Volume − together for 0.6 seconds** to open or close settings. It works without a controller. You can pinch the sticks on your transmitter without triggering the menu.

| Channel selection | Receiver settings |
| --- | --- |
| [![Raceband 7 selected at 5880 MHz](docs/quest/channel.png)](docs/quest/channel.png) | [![Quest 1 fixed at 20 MS/s with antenna combining](docs/quest/signal.png)](docs/quest/signal.png) |

<details>
<summary>Video size, picture settings and the headset view</summary>

| Video size and aspect ratio | Picture settings |
| --- | --- |
| ![View controls](docs/quest/view.png) | ![Picture controls](docs/quest/picture.png) |

![Built-in test card in the Quest 1 stereo view](docs/quest/test-card.png)

The menu captures come from the Quest 1 panel before lens distortion. The stereo screenshot shows the built-in test card.

</details>

## What changed

- A head-locked 960 × 720 OpenXR surface keeps the picture in front of both eyes. Adjust its size under **View → Size**.
- Sampling is fixed at **20 MS/s**. At 40 MS/s we saw stalls and image distortion. The decoder sends image strips as they arrive, without waiting for a complete field.
- A single HUD line shows the channel, output and per-antenna SNR, and headset battery. Right-hand tracking is used only while settings are open.

## Quick start

Sideload the APK, connect the adapter directly over USB OTG and start **fpvDROID Quest VR R8** from Unknown Sources. Grant USB access again if the adapter reconnects in USB 3 mode. Select the transmitter channel. A fresh install starts on R7 (5880 MHz).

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
