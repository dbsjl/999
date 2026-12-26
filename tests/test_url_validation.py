import pytest
from fastapi import HTTPException
from relay.main import search_public_vk_videos, validate_public_vk_url

@pytest.mark.parametrize("url", [
    "https://vk.com/video-123_456",
    "https://m.vk.com/video-123_456",
    "https://vkvideo.ru/video-123_456",
])
def test_accepts_vk_https_links(url):
    assert validate_public_vk_url(url) == url

@pytest.mark.parametrize("url", [
    "http://vk.com/video-1_2",
    "https://example.com/video-1_2",
    "https://vk.com.evil.example/video-1_2",
    "https://user:pass@vk.com/video-1_2",
    "https://vk.com/",
])
def test_rejects_unsafe_or_incomplete_links(url):
    with pytest.raises(HTTPException):
        validate_public_vk_url(url)

def test_vk_search_requires_provider_key(monkeypatch):
    monkeypatch.setattr("relay.main.CRAWLORA_API_KEY", "")
    with pytest.raises(HTTPException) as exc:
        search_public_vk_videos("test")
    assert exc.value.status_code == 503
    assert "CRAWLORA_API_KEY" in exc.value.detail
