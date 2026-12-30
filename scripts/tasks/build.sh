#!/usr/bin/env bash
# desc: ファームウェア(ESP32)をビルドする(build/firmware。ビルダーコンテナ内)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
# sdkconfig は build/ 側に置き、ソースツリーを汚さない(設定の正は src/firmware/sdkconfig.defaults)
# ESP-IDF は、すでにある sdkconfig の値を sdkconfig.defaults より優先する。defaults を変えたら sdkconfig を作り直す
# (phase07 Step 2: パーティション表の設定が手元の古い sdkconfig に負けて反映されなかった)
cfg="$REPO_ROOT/build/firmware/sdkconfig"
if [[ -f "$cfg" && "$REPO_ROOT/src/firmware/sdkconfig.defaults" -nt "$cfg" ]]; then
  echo "build: src/firmware/sdkconfig.defaults が build/firmware/sdkconfig より新しいので、sdkconfig を作り直す"
  rm -f "$cfg"
fi
# Wi-Fi の認証情報はファームウェアに入れない。本体で設定する(REQ-012、REQ-110)。
# 前の版で使っていた KYOU_WIFI_* が .env.local に残っていても使わない。前の版が作ったヘッダ(値が入っている)も消す
rm -f "$REPO_ROOT/build/secrets/wifi_credentials.h"
if [[ -n "${KYOU_WIFI_SSID:-}${KYOU_WIFI_PASSWORD:-}" ]]; then
  if [[ -n "${GITHUB_ACTIONS:-}" ]]; then
    echo "build: CI に Wi-Fi の認証情報を置かない。KYOU_WIFI_* を消してください" >&2
    exit 1
  fi
  echo "build: .env.local の KYOU_WIFI_* は、もう使いません(Wi-Fi は本体で設定します)。消してかまいません"
fi
# 値はコンテナに環境変数で渡さない(docker の引数に出さない)
# go-han の接続先とトークン(REQ-010): GOHAN_URL / DEVICE_TOKEN から、同じ渡し方で。片方だけ・https でないときは、ここで止まる
if [[ -n "${GITHUB_ACTIONS:-}" && -n "${GOHAN_URL:-}${DEVICE_TOKEN:-}" ]]; then
  echo "build: CI では go-han の接続先とトークンを使わない(成果物に入れないため)。GOHAN_URL と DEVICE_TOKEN を消してください" >&2
  exit 1
fi
python3 -I "$REPO_ROOT/scripts/lib/gohan_credentials.py" "$REPO_ROOT/build/secrets/gohan_credentials.h"
in_builder 'idf.py -C src/firmware -B "$PWD/build/firmware" -D SDKCONFIG="$PWD/build/firmware/sdkconfig" -D KYOU_SECRETS_DIR="$PWD/build/secrets" build'
