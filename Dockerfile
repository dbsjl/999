FROM python:3.12-slim
RUN apt-get update && apt-get install -y --no-install-recommends ffmpeg && rm -rf /var/lib/apt/lists/*
WORKDIR /app
COPY requirements.txt .
RUN pip install --no-cache-dir -r requirements.txt
COPY relay ./relay
ENV CACHE_DIR=/tmp/vkvideo-cache
EXPOSE 8080
CMD ["uvicorn", "relay.main:app", "--host", "0.0.0.0", "--port", "8080"]
