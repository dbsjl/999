# VK Video PSP

Homebrew prototype for Sony PSP to browse **public VK video links without VK account login**.

## Current status

This repository is a starter project, not a working VK streaming client yet.

- [x] PSPSDK application skeleton
- [x] PSP controls and on-device status screen
- [ ] Public VK link parsing
- [ ] A small HTTPS-capable relay that resolves public video pages
- [ ] PSP-compatible MP4/H.264/AAC stream delivery
- [ ] Playback integration and device testing

## Important compatibility note

The PSP's built-in browser and networking stack are too old for many modern HTTPS/TLS and VK web pages. A relay service will likely be required. It must only process public videos, must not bypass private-video restrictions, DRM, or VK access controls, and should not ask for VK credentials.

The PSP generally needs a compatible MP4 file/stream; a normal VK page URL is not itself a playable video URL. This prototype does not yet resolve or play VK videos.

## Build

Install the PSPSDK toolchain (for example, using the PSPDEV environment), then run:

```sh
make
```

The build should produce `EBOOT.PBP` in the project root. Copy it to:

```
ms0:/PSP/GAME/VKVIDEO/EBOOT.PBP
```

## Controls

- START: exit
- CROSS: refresh the prototype status screen

## License

MIT. See [LICENSE](LICENSE).
