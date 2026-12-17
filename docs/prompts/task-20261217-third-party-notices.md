# task-20261217-third-party-notices: ファームウェアと PDF に入る第三者のライセンス表示

- 作成日: 2026-12-17
- 種類: 保守
- 出所: U-18(U-16 から分けた)。wurly200a の依頼(「続きをお願いします」、会話、2026-12-17。前の報告で、次は U-18 と伝えていた)
- 関係する REQ: [REQ-108](../requirements/REQ-108.md)(Release。状態は変えない)

## 目的

Release の zip に、ファームウェアに入っている第三者のソフトウェアとフォントの著作権表示・ライセンス文を同梱する。設計書の PDF に埋め込まれるフォントの表示も足す。
これで、M1 の Release(タグ `m1`)を出せるようにする。

## 前提・既知の事実

2026-12-17 に調べたこと(再調査しない):

- Release の zip は、CI の artifact `firmware`(`kyou-board.bin`、`bootloader.bin`、`partition-table.bin`、`flasher_args.json`)をまとめたもの(`.github/workflows/release.yml`)。ライセンスの表示は入っていない
- アプリにリンクされる候補は `build/firmware/kyou-board.map` のアーカイブ(`*.a`)で分かる。大きく分けて:

| もの | ライセンス | 文のある場所(ビルダーの中) |
|---|---|---|
| ESP-IDF 5.5.5 のコンポーネント、ブートローダー | Apache-2.0 | `/opt/esp-idf/LICENSE` |
| Wi-Fi・PHY・coex のバイナリのライブラリ(`libnet80211.a`、`libphy.a` など) | ファイルを読んで確かめる | `components/esp_wifi/lib/LICENSE`、`esp_phy/lib/LICENSE`、`esp_coex/lib/LICENSE` |
| FreeRTOS | MIT | `components/freertos/FreeRTOS-Kernel/LICENSE.md` |
| lwIP | BSD | `components/lwip/lwip/COPYING` |
| Mbed TLS | Apache-2.0 | `components/mbedtls/mbedtls/LICENSE` |
| wpa_supplicant | BSD | `components/wpa_supplicant/COPYING` |
| Newlib | BSD など | `components/newlib/COPYING.NEWLIB` |
| TLSF(heap)、Xtensa、net80211 など | BSD、MIT | まとめは `docs/en/COPYRIGHT.rst`。文そのものはソースの先頭にあるものがある |
| libgcc、libstdc++ | GPL-3.0 と GCC Runtime Library Exception(推定。文を読んで確かめる) | ツールチェーンの `share/licenses/` |
| LVGL 9.6.0 | MIT | `src/firmware/managed_components/lvgl__lvgl/LICENCE.txt` |
| `espressif/esp_lcd_qemu_rgb` 1.0.2 | 同梱の `LICENSE` を読んで確かめる | `src/firmware/managed_components/espressif__esp_lcd_qemu_rgb/LICENSE` |
| 画面のフォント(PixelMplus) | M+ FONT LICENSE(表示の義務はない) | `src/ui/fonts/README.md` |

- 設計書の PDF に埋め込まれているフォントは、Noto Sans CJK JP、DejaVu Sans Mono、Libertinus Serif(`pdffonts` で確認)。どれも使う字だけの埋め込み。U-18 に書いた SIL OFL 1.1 のほかに、DejaVu のライセンスがある
- リポジトリ自体は MIT-0。README の「ライセンス」に、MIT-0 でない同梱物を書いてある

## 決めること(マージが承認)

1. **表示の作り方:** 推奨は、**対応の表を人が読める形でコミットし、文はビルドのときに集めて 1 つのファイルにする。**
   - 表 `src/firmware/third_party.toml`: アーカイブの名前 → もの・版・ライセンス・文のファイル
   - `scripts/run.sh notices` が、`kyou-board.map` のアーカイブを表と突き合わせ、`build/firmware/THIRD-PARTY-NOTICES.txt` を作る。**表にないアーカイブがあれば失敗する**ので、部品が増えたときに表示の漏れに気づける
   - ほかの案: 全部手で書いたファイルをコミットする。仕組みは小さいが、版を上げたときや部品を足したときに、古くなっても気づけない
2. **入れる範囲:** 推奨は、**リンクされたアーカイブの単位で、迷ったら入れる。** 実際には使われない部分の表示が混ざるが、足りないより安全
3. **PDF:** 推奨は、**設計書の「設計判断の一覧」の章の末尾に、埋め込んだフォントの名前とライセンスを 1 つの表で書く**(全文は載せない)

注意: ここで作るのは、各ライセンスの文を読んで表示を漏らさないための仕組みで、法律の専門家の確認ではない。

## やること

1. 表示の生成、Release への同梱、文書(ブランチ: `t/third-party-notices/notices`)
   - `src/firmware/third_party.toml`、`scripts/tasks/notices.sh` と `scripts/lib/` のスクリプトを作る。上の表の「確かめる」「推定」は、文を読んで確定する。文の中にバイナリの配布の条件(使えるチップの限定など)があれば、results と README に書く
   - `build` のあと、`ci` と CI の `program` ジョブで実行し、artifact `firmware` に `THIRD-PARTY-NOTICES.txt` を足す(`release.yml` は artifact をそのまま zip にするので、Release にも入る)
   - 設計書にフォントの表を足す。README の「ライセンス」の U-18 への参照を、同梱するファイルの説明に直す。`docs/deliverables.md` のファームウェアの行に足す
   - 完了確認: `scripts/run.sh ci` が通る。表から 1 行消すと `notices` が失敗する。PR の CI の artifact `firmware` に `THIRD-PARTY-NOTICES.txt` が入っている

マージ後に確かめることはないので、`docs/procedures/task.md` に従い、作業の PR に close を含める(U-18 のクローズも)。

## 完了条件

- CI の artifact `firmware` に、リンクされたものすべての表示とライセンス文が入っている
- 表にないアーカイブがリンクされると CI が失敗する
- 設計書に、埋め込んだフォントのライセンスが書かれている
- U-18 がクローズし、作業が main に入っている
- `scripts/run.sh ci` が通る

## 範囲外

- タグ `m1` の push と Release の確認(U-11)。この task のあとに、wurly200a の承認を得て行う
- ホストの実行ファイルとコンテナのイメージ(配っていない)
- リポジトリ自体のライセンスの変更
