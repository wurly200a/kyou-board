---
reqs: [REQ-005, REQ-110]
state: draft
---

# 7. 時刻・ネットワーク

- 時刻は NTP で同期し、タイムゾーンは JST。
- ネットワーク: 実機は Wi-Fi、QEMU は open_eth(ADR-0005)。アプリからは esp_netif 経由で区別しない。
- Wi-Fi の認証情報はリポジトリに含めない(`.env.local` / CI secrets から渡す)。

## 未確定

- 時刻未同期時の動作、電源断後の時刻保持 — phase07
- 認証情報をファームウェアに渡す方法(ビルド時埋め込み / 実行時設定)— phase07
