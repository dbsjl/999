from __future__ import annotations
import hashlib, json, os, re, subprocess, tempfile, threading, time
from pathlib import Path
from urllib.error import HTTPError, URLError
from urllib.parse import urlencode, urlparse
from urllib.request import Request, urlopen
import yt_dlp
from fastapi import FastAPI, HTTPException, Query
from fastapi.responses import FileResponse

app = FastAPI(title="VK Video PSP relay", version="0.2.0")
CACHE_DIR = Path(os.getenv("CACHE_DIR", "/tmp/vkvideo-cache"))
CACHE_DIR.mkdir(parents=True, exist_ok=True)
MAX_CACHE_AGE = int(os.getenv("MAX_CACHE_AGE_SECONDS", "21600"))
MAX_SOURCE_SECONDS = int(os.getenv("MAX_SOURCE_SECONDS", "7200"))
CRAWLORA_API_KEY = os.getenv("CRAWLORA_API_KEY", "").strip()
ALLOWED_HOSTS = {"vk.com", "www.vk.com", "m.vk.com", "vkvideo.ru", "www.vkvideo.ru", "video.vk.com"}
ID_RE = re.compile(r"^[a-f0-9]{64}$")
locks: dict[str, threading.Lock] = {}
locks_guard = threading.Lock()

def validate_public_vk_url(value: str) -> str:
    parsed = urlparse(value)
    host = (parsed.hostname or "").lower()
    if parsed.scheme != "https" or host not in ALLOWED_HOSTS:
        raise HTTPException(status_code=400, detail="Only public HTTPS links from VK are accepted.")
    if parsed.username or parsed.password or not parsed.path or parsed.path == "/":
        raise HTTPException(status_code=400, detail="The VK video URL is incomplete or invalid.")
    return value

def cache_path(video_id: str) -> Path:
    if not ID_RE.fullmatch(video_id):
        raise HTTPException(status_code=400, detail="Invalid video id.")
    return CACHE_DIR / f"{video_id}.mp4"

def search_public_vk_videos(query: str, sort: int = 2) -> dict:
    if not CRAWLORA_API_KEY:
        raise HTTPException(status_code=503, detail="VK search is not configured. Set CRAWLORA_API_KEY on the relay server; no VK login is needed.")
    params = urlencode({"q": query, "sort": str(sort), "content_type": "all", "lang": "ru"})
    req = Request("https://api.crawlora.net/api/v1/vk/video/search?" + params,
                  headers={"x-api-key": CRAWLORA_API_KEY, "Accept": "application/json"})
    try:
        with urlopen(req, timeout=20) as response:
            payload = json.loads(response.read(2 * 1024 * 1024).decode("utf-8"))
    except HTTPError as exc:
        if exc.code in (400, 403, 404, 429, 503):
            raise HTTPException(status_code=503, detail="VK search provider rejected or rate-limited the request.") from exc
        raise HTTPException(status_code=502, detail="VK search provider is unavailable.") from exc
    except (URLError, TimeoutError, OSError, ValueError) as exc:
        raise HTTPException(status_code=502, detail="Could not contact the VK search provider.") from exc
    if not isinstance(payload, dict) or "data" not in payload:
        raise HTTPException(status_code=502, detail="VK search provider returned an unexpected response.")
    return payload["data"]

@app.get("/health")
def health():
    return {"ok": True, "service": "vk-video-psp-relay"}

@app.get("/api/search")
def search(q: str = Query(..., min_length=2, max_length=120), sort: int = Query(2, ge=0, le=2)):
    return {"provider": "vk-public-catalog", "data": search_public_vk_videos(q.strip(), sort)}

def get_video_info(url: str) -> dict:
    opts = {"quiet": True, "no_warnings": True, "noplaylist": True, "skip_download": True}
    try:
        with yt_dlp.YoutubeDL(opts) as ydl:
            info = ydl.extract_info(url, download=False)
    except Exception as exc:
        raise HTTPException(status_code=422, detail="Could not read this public VK video. It may be private, removed, or unavailable.") from exc
    if not isinstance(info, dict) or info.get("is_live"):
        raise HTTPException(status_code=422, detail="Live streams and unavailable videos are not supported.")
    duration = info.get("duration")
    if duration is not None and duration > MAX_SOURCE_SECONDS:
        raise HTTPException(status_code=413, detail="This video is longer than the relay limit.")
    source = info.get("url")
    if not source:
        formats = [f for f in info.get("formats", []) if f.get("url") and f.get("vcodec") != "none"]
        if not formats:
            raise HTTPException(status_code=422, detail="No public video stream was found.")
        formats.sort(key=lambda f: (f.get("height") or 0, f.get("tbr") or 0))
        source = formats[-1]["url"]
    return {"title": str(info.get("title") or "VK video")[:160], "source": source}

@app.get("/api/info")
def info(url: str = Query(..., min_length=12, max_length=2048)):
    url = validate_public_vk_url(url)
    result = get_video_info(url)
    return {"title": result["title"], "format": "MP4 / H.264 baseline / AAC-LC", "playback": "download-and-play"}

@app.get("/api/video/{video_id}")
def video(video_id: str, url: str = Query(..., min_length=12, max_length=2048)):
    url = validate_public_vk_url(url)
    expected_id = hashlib.sha256(url.encode("utf-8")).hexdigest()
    if video_id != expected_id:
        raise HTTPException(status_code=400, detail="Video id does not match the supplied VK URL.")
    target = cache_path(video_id)
    if target.exists() and time.time() - target.stat().st_mtime > MAX_CACHE_AGE:
        target.unlink(missing_ok=True)
    with locks_guard:
        lock = locks.setdefault(video_id, threading.Lock())
    with lock:
        if not target.exists():
            resolved = get_video_info(url)
            fd, temp_name = tempfile.mkstemp(prefix="vkpsp-", suffix=".mp4", dir=CACHE_DIR)
            os.close(fd)
            temp_path = Path(temp_name)
            command = ["ffmpeg", "-nostdin", "-hide_banner", "-loglevel", "error", "-i", resolved["source"],
                "-t", str(MAX_SOURCE_SECONDS), "-vf",
                "scale=w=480:h=272:force_original_aspect_ratio=decrease,pad=480:272:(ow-iw)/2:(oh-ih)/2,setsar=1",
                "-r", "25", "-c:v", "libx264", "-profile:v", "baseline", "-level", "3.0",
                "-pix_fmt", "yuv420p", "-b:v", "700k", "-maxrate", "900k", "-bufsize", "1400k",
                "-c:a", "aac", "-profile:a", "aac_low", "-b:a", "96k", "-ac", "2", "-ar", "44100",
                "-movflags", "+faststart", "-y", str(temp_path)]
            try:
                subprocess.run(command, check=True, timeout=MAX_SOURCE_SECONDS + 600)
                if not temp_path.exists() or temp_path.stat().st_size < 1024:
                    raise RuntimeError("Transcoder produced an empty file")
                temp_path.replace(target)
            except (subprocess.SubprocessError, OSError, RuntimeError) as exc:
                temp_path.unlink(missing_ok=True)
                raise HTTPException(status_code=502, detail="Could not convert this video to PSP-compatible MP4.") from exc
    return FileResponse(target, media_type="video/mp4", filename="vk-video-psp.mp4")

@app.get("/api/id")
def video_id(url: str = Query(..., min_length=12, max_length=2048)):
    safe_url = validate_public_vk_url(url)
    return {"id": hashlib.sha256(safe_url.encode("utf-8")).hexdigest()}

@app.get("/api/download")
def download(url: str = Query(..., min_length=12, max_length=2048)):
    safe_url = validate_public_vk_url(url)
    video_id = hashlib.sha256(safe_url.encode("utf-8")).hexdigest()
    return video(video_id, safe_url)
