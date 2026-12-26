# VK Video PSP relay (experimental)

This optional relay accepts **public HTTPS VK video links only**, extracts a publicly available stream without cookies or account credentials, and converts it to a PSP-oriented MP4 (480x272, H.264 Baseline, AAC-LC).

It does not log in to VK, access private videos, bypass DRM, or defeat age/region/access restrictions. A link that requires an account or other permission will fail.

## Run locally

Requirements: Docker.

```sh
docker build -t vk-video-psp-relay .
docker run --rm -p 8080:8080 vk-video-psp-relay
```

Check `http://localhost:8080/health`.

## API

1. `GET /api/info?url=<URL-encoded-public-VK-video-link>` resolves metadata.
2. `GET /api/id?url=<URL-encoded-public-VK-video-link>` returns a stable cache ID.
3. `GET /api/video/<id>?url=<URL-encoded-public-VK-video-link>` converts and returns an MP4.\n4. `GET /api/download?url=<URL-encoded-public-VK-video-link>` is the simpler endpoint used by the PSP app.

The first conversion may take a while. Files are cached temporarily in the container and disappear when it is removed. Put the relay behind HTTPS before using it outside your own network. Do not expose an unrestricted relay to the public internet.

## Limitations

- VK's page formats and yt-dlp support can change.
- Only public, directly playable videos are intended.
- The PSP client calls `/api/download` and saves the returned MP4 to `ms0:/VIDEO/VKVIDEO.MP4`. It does not yet include an embedded video player; open the file from the PSP Video menu.
- This prototype has no user authentication or rate limiting. Keep it private.


## PSP client connection

Edit `src/config.h` and set `VKVIDEO_RELAY_BASE` to the private-LAN address of the computer running this relay (for example, `http://192.168.1.20:8080`). The PSP and relay computer must be on the same trusted Wi-Fi network. The PSP client currently uses plain HTTP for this local connection because legacy PSP TLS support is not reliable with modern HTTPS servers. Do not expose port 8080 to the public internet or use this prototype on an untrusted network.
