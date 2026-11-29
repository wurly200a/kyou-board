# ホスト用ビルドのイメージ(ADR-0014)。ビルダー(BUILDER_IMAGE、ADR-0010)に SDL2 の開発用パッケージを足す。
# scripts/lib/builder.sh の in_host_builder が毎回 docker build する(キャッシュが効く)
ARG BUILDER_IMAGE
FROM ${BUILDER_IMAGE}
RUN apt-get update \
 && apt-get install -y --no-install-recommends libsdl2-dev \
 && rm -rf /var/lib/apt/lists/*
