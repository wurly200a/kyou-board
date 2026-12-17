# task-20261217-third-party-notices 結果: ファームウェアと PDF に入る第三者のライセンス表示

- 期間: 2026-12-17 〜 2026-12-17
- prompt: `docs/prompts/task-20261217-third-party-notices.md`(Addendum の有無: なし)

## 要約

ファームウェアの artifact と Release の zip に、第三者の著作権表示とライセンス文をまとめた `THIRD-PARTY-NOTICES.txt` が入るようになった。
表にないものがリンクされると CI が失敗する。設計書の PDF に埋め込んだフォントの表も足した。

## PR

| 内容 | PR |
|---|---|
| prompt | #176 |
| 作業と close | #PRNUM |

## 判断と理由

- 対応の表をコミットし、文はビルドのたびに集める。リンクされたアーカイブはすべて対象、PDF のフォントは設計書の表(ADR-0029。wurly200a が #176 をマージして承認、2026-12-17)
- アーカイブは、リンカの `.map` の「Archive member included」の節(実際にリンクされたもの)から拾う。ブートローダーの `.map` も見る
- 「迷ったら入れる」に従い、認証情報なしのビルド(CI)で Wi-Fi の部品が外れても、net80211 などの表示は残す

## 確かめたこと

- prompt で「確かめる」「推定」としたもの(ビルダーの中の文を読んだ): Wi-Fi・PHY・coex のバイナリのライブラリと `esp_lcd_qemu_rgb` は Apache-2.0。使えるチップの限定のような、配布の条件の追加はない。libgcc と libstdc++ は GPL-3.0 と GCC Runtime Library Exception 3.1
- prompt になかったもの: LVGL の `lv_math.c` に、別の著者の MIT のコード(UnitBezier、Gaëtan Renaudeau)がある。表に足した
- TLSF と net80211 の文は、上流のリポジトリのファイルの先頭から写した(`src/firmware/licenses/`)。Wi-Fi のライブラリが使っている net80211 の版と、上流の今の著作権の年が同じかは分からない
- `scripts/run.sh notices`: 14 の部品、60 のアーカイブ。表から `liblwip.a` を消すと失敗し、出力も残らない
- `scripts/run.sh ci` が通る

## 問題・学び

- ライセンス文を記憶から書いたものは、上流と著作権の行や言い回しが違っていた。文は必ず元のファイルから写す
- アーカイブの単位より細かいもの(アーカイブの中の、別の著者のコード)は自動では見つからない。LVGL や ESP-IDF の版を上げるときに見直す(ADR-0029)

## 持ち越し

- Release の zip に入ったことの確認は、タグ `m1` の Release で行う(U-11)
