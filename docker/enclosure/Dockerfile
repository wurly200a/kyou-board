# 筐体の CAD(build123d)を動かすイメージ(phase10、ADR-0030)。
# .github/workflows/enclosure-image.yml を手動で実行して ghcr に push し、手元と CI はそのイメージを使う。
# タグは docker/enclosure/TAG。中身を変えたら TAG を上げてからワークフローを実行する(同じタグは上書きしない)。
#
# 依存は requirements.txt(ハッシュ付き)で固定する。作り直し方:
#   uv pip compile docker/enclosure/requirements.in --generate-hashes --python-version 3.12 \
#     --python-platform x86_64-manylinux_2_28 --no-header -o docker/enclosure/requirements.txt
FROM python:3.12-slim@sha256:5b5fe805d367f8f5a359ded6ab2652b7f9a206453ee6ee789c0045ba6ec15016
# build123d の形状のカーネル(nanocct)が libGL・libX11 にリンクしている。libgl1 だけで足りることを確かめた(phase10 Step 1a)
RUN apt-get update \
 && apt-get install -y --no-install-recommends libgl1 \
 && rm -rf /var/lib/apt/lists/*
COPY requirements.txt /tmp/requirements.txt
RUN pip install --no-cache-dir --require-hashes --no-deps -r /tmp/requirements.txt \
 && rm /tmp/requirements.txt
LABEL org.opencontainers.image.source="https://github.com/wurly200a/kyou-board"
LABEL org.opencontainers.image.description="build123d for the kyou-board enclosure"
LABEL org.opencontainers.image.licenses="MIT-0"
