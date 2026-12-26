# VK Video PSP

Homebrew prototype for Sony PSP focused on public VK videos without VK account login.

## Project status

- [x] PSPSDK application skeleton and PSP-style menu
- [x] Public-link-only relay prototype
- [x] H.264 Baseline / AAC-LC MP4 conversion pipeline
- [x] Automated checks for relay URL validation and container build
- [ ] PSP-side network client and on-screen URL entry
- [ ] PSP video playback integration
- [ ] End-to-end testing on real PSP hardware

## Architecture

The PSP is too old for many modern HTTPS/TLS endpoints. The optional relay in `relay/` runs on a modern computer/server: it accepts public HTTPS VK video links, uses yt-dlp without cookies or credentials to resolve available public media, then uses FFmpeg to convert it to a PSP-oriented MP4 (480x272, H.264 Baseline, AAC-LC).

The relay intentionally rejects non-VK hosts and does not log in, access private videos, bypass DRM, or defeat age, region, or other access restrictions. Some public videos may still be unavailable because of VK changes or source restrictions.

See [relay/README.md](relay/README.md) for setup and API details. Keep the relay private; it has no authentication or rate limiting yet. Use HTTPS if accessing it over a network.

## Build the PSP app

Install PSPSDK, then run:

```sh
make
```

The intended output is `EBOOT.PBP`. Install it at:

```
ms0:/PSP/GAME/VKVIDEO/EBOOT.PBP
```

The current PSP executable is still an interface prototype; it does not yet call the relay or play video.

## CI

GitHub Actions runs relay URL-validation tests, builds the relay container, and attempts a PSPSDK build. If the PSP build succeeds, `EBOOT.PBP` is uploaded as an Actions artifact.

## License

MIT. See [LICENSE](LICENSE).
