# VK Video PSP

Homebrew prototype for Sony PSP to find and play publicly accessible VK videos without signing in to VK.

## Current status

- [x] PSP URL-entry menu and downloader
- [x] Relay conversion of public VK videos to PSP-oriented MP4
- [x] Relay /api/search endpoint for VK's signed-out video catalog (optional Crawlora API key)
- [x] Relay URL validation and search-configuration tests
- [ ] PSP search screen connected to relay results
- [ ] PSMF/PMF muxing and native sceMpeg playback in the PSP app
- [ ] Tested on real PSP hardware

## Search setup

The relay queries VK's public signed-out video catalog through Crawlora. This requires no VK account, cookie, or user token, but does require a separate Crawlora API key. The provider documents a free monthly allowance and paid usage beyond its plan limits; check its current terms and pricing.

Set the key only on the relay computer, never in PSP source code:

    export CRAWLORA_API_KEY="your-key"
    uvicorn relay.main:app --host 0.0.0.0 --port 8080

Then call GET /api/search?q=... . If no key is configured, the endpoint returns a clear 503 error. Provider docs: https://crawlora.net/docs/vk/vk-video-search

## Playback status

The current PSP client is still a downloader, not an embedded player. It saves converted MP4 to ms0:/VIDEO/VKVIDEO.MP4; open it from the PSP XMB Video menu. The search endpoint is server-side only and is not yet displayed in the PSP interface.

Native PSP playback needs Sony PSMF/PMF with H.264 video and ATRAC3+ audio; ordinary MP4 is not accepted by sceMpeg. Technical reference: https://www.ppsspp.org/docs/development/ppsspp-internals/mpeg/

## Existing downloader setup

1. Run the relay on a computer on your private home network. Follow relay/README.md.
2. Edit src/config.h and set VKVIDEO_RELAY_BASE to that computer's LAN address, e.g. http://192.168.1.20:8080.
3. Build the PSP homebrew with PSPSDK.
4. Connect the PSP to the same Wi-Fi network, launch the app, enter a public VK video URL, then choose Download.
5. The converted file is saved to ms0:/VIDEO/VKVIDEO.MP4; open it from the PSP XMB Video menu.

The PSP client uses HTTP only for the private-LAN hop. Keep the relay on a trusted private network and do not port-forward its port to the public internet.

## Access and compatibility

Only public HTTPS VK links are accepted. The relay does not request VK credentials, access private videos, bypass DRM, or defeat access restrictions. The current converter makes 480x272 H.264 Baseline / AAC-LC MP4 and the PSP app does not yet include a video decoder.

## Build

Install PSPSDK and run make. The CI build uses ghcr.io/pspdev/pspsdk:latest. Expected output: EBOOT.PBP. Install at ms0:/PSP/GAME/VKVIDEO/EBOOT.PBP.

## License

MIT. See LICENSE.
