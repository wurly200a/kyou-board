# phase10 Step 0 の測定用(probe-enclosure)。採用する形は Step 0 の結果で決める
FROM python:3.12-slim
RUN apt-get update && apt-get install -y --no-install-recommends libgl1 libglib2.0-0 libxrender1 && rm -rf /var/lib/apt/lists/*
ARG BUILD123D_VERSION=0.15.0
RUN pip install --no-cache-dir "build123d==${BUILD123D_VERSION}"
