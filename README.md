# VK Video PSP

Homebrew prototype for Sony PSP to save publicly accessible VK videos to the Memory Stick, without signing in to VK.

## Current status

- [x] PSP menu and on-screen keyboard for a public VK video URL
- [x] PSP network setup dialog and HTTP download client
- [x] Relay endpoint that converts public videos to PSP-oriented MP4
- [x] Container image and relay URL-validation tests
- [x] GitHub Actions workflow for relay tests/container and PSP build
- [ ] Verified build on GitHub Actions
- [ ] Tested download on real PSP hardware
- [ ] Automatic playback inside the app (current flow saves to the PSP Video folder)

## How it is intended to work

1. Run the relay on a computer on your private home network. Follow [relay/README.md](relay/README.md).
2. Edit `src/config.h` and set `VKVIDEO_RELAY_BASE` to that computer's LAN address, e.g. `http://192.168.1.20:8080`.
3. Build the PSP homebrew with PSPSDK.
4. Connect the PSP to the same Wi-Fi network, launch the app, choose **Enter public VK video link**, and paste a public VK video URL.
5. Choose **Download saved video again**. The converted file is written to `ms0:/VIDEO/VKVIDEO.MP4`; open it from the PSP XMB Video menu.

The PSP client uses HTTP only for the private-LAN hop to the relay because the original PSP's TLS stack is too old for many modern HTTPS services. Keep the relay on a trusted private network. Do not port-forward its port to the public internet.

## Access and compatibility

The relay accepts public HTTPS links from VK domains only. It does not request VK credentials, log in, access private videos, bypass DRM, or defeat region/age/access restrictions. Public videos can still fail if VK changes its pages or the video is otherwise unavailable.

The relay converts video to 480x272 H.264 Baseline and AAC-LC MP4. The current PSP client downloads the file but does not yet embed a video decoder/player; playback is handed off to the PSP's Video menu.

## Build

Install PSPSDK and ensure its compiler tools are on `PATH`, then run:

```sh
make
```

The CI build uses the official `ghcr.io/pspdev/pspsdk:latest` container image. To build locally with Docker, the command below discovers the SDK and compiler paths inside the image:

```sh
docker run --rm -v "$PWD:/project" -w /project ghcr.io/pspdev/pspsdk:latest sh -lc 'SDK_MAK="$(find / -path "*/lib/build.mak" -print -quit 2>/dev/null)"; PSP_GCC="$(find / -type f -name psp-gcc -print -quit 2>/dev/null)"; test -n "$SDK_MAK" && test -n "$PSP_GCC"; SDK_DIR="${SDK_MAK%/lib/build.mak}"; export PATH="$(dirname "$PSP_GCC"):$PATH"; make PSPSDK="$SDK_DIR" clean; make PSPSDK="$SDK_DIR"'
```

Expected output: `EBOOT.PBP`. Install it at:

```
ms0:/PSP/GAME/VKVIDEO/EBOOT.PBP
```

## CI

GitHub Actions runs URL validation tests, builds the relay container, and attempts the PSPSDK build. If successful, the PSP executable is uploaded as an Actions artifact.

## License

MIT. See [LICENSE](LICENSE).
