# Phase 08a 結果: 表示(今日・明日の品目)

- 期間: 2026-12-13 〜 2026-12-13
- prompt: `docs/prompts/phase08a.md`(Addendum の有無: あり。Step 0 の承認)

## Step 0 の結果

親の Step 0(`docs/results/phase08.md`)で形は決まっているので、残りの確認だけをした。新しく測ったものはない(フォントと固定の時刻は親の調査 1・2)。
今のコードを読んで分かったこと: LVGL は画面を変えたときに `Ui::refresh()`(`lv_refr_now`)で描くだけで、LVGL のタイマーは回していない。ファームウェアの `app_main` は画面を 1 回描いて戻る。

### 決めること 1: 4 行目(通知がないとき)

| 案 | 中身 | 例(2026-12-16 水 15:00) |
|---|---|---|
| (a) 推奨 | 今日・明日に出ていない品目のうち、次の収集がいちばん近いもの | 「次の可燃 12/18(金)」 |
| (b) | 隔週など、毎週ではない品目の次の収集 | 「次の不燃 12/24(木)」 |
| (c) | 空ける | — |

- (a) はルールの種類に依存しない。同じ日なら、ルールのデータの品目の順。
- 未同期のときの 4 行目は「Wi-Fi を確かめて」(案のとおり)。

### 決めること 2: 描き直しの間隔とループ

- ロジックを 250 ms ごとに呼び(08b の LED の点滅に足りる)、画面の中身が前と変わったときだけ描く。時刻は分までなので、描くのはふつう 1 分に 1 回。日付の変わり目もこれで描き直る。
- ホスト: `kyou-host` の SDL のループ(16 ms)の中で、250 ms ごとに呼ぶ。
- ファームウェア: `app_main` を戻らないループにして、これをアプリのタスクにする(新しいタスクは作らない)。LVGL はこのタスクだけから触る(今も `app_main` だけが触っている)。入力のタスクのイベントを画面に反映するのは 08b(キューで渡す)。

### 決めること 3: ロジックの形

core に `kyou::reminder`(`kyou/reminder.hpp`)を置く。08b で通知と「済み」を足せる形にする。

```cpp
enum class Icon { None, Fire, Bottle, Bulb, Branch };
struct ItemView { std::string name; Icon icon; };             // 表示名(漢字 2 文字)とアイコン
struct DayView { std::vector<ItemView> items; };               // 08b で done・強調を足す
struct View {
    std::string header;          // "12/16(水) 15:00" / "--/--(-) --:--"
    bool synced;
    DayView today, tomorrow;     // 未同期なら空
    std::string note;            // 4 行目
};
View make_view(const collection::Schedule&, std::optional<std::chrono::sys_seconds> now);
```

- 文字列(見出し、「なし」以外の決まった文、曜日)はロジックが作り、単体テストで確かめる。画面(`src/ui`)は `View` を描くだけ(「今日」「明日」「なし」の配置とアイコンの絵は画面の側)。
- `View` は `==` で比べられるようにし、変わったときだけ描く。

### 決めること 4: フォントの字の集め方と確かめ方

- `scripts/run.sh font` が字を集める範囲: ロジックと画面のソース(`src/core/src/reminder*.cpp`、`src/ui/src/*.cpp`)の**文字列のリテラルの中**の ASCII 以外の字、ルールのデータ(`src/rules/*.rules`)の `short=` の値、ASCII の印字できる字(0x20〜0x7E)。コメントの字は入れない(コメントは日本語なので、全部入れると大きくなる)。
- 生成物: `src/ui/fonts/kyou_font_12.c`(コミット)。集めた字の一覧も `src/ui/fonts/kyou_font_12.chars` にコミットし、差分で増減が見えるようにする。
- 単体テスト: 曜日、決まった文、`default.rules` の表示名のすべての字が、フォントにあることを LVGL で確かめる(`lv_font_get_glyph_dsc`)。足りなければ失敗し、`scripts/run.sh font` を促す。

### 決めること 5: ルールの埋め込みと誤りの出し方

- ファームウェア: `src/firmware/main/CMakeLists.txt` の `EMBED_TXTFILES` で `src/rules/default.rules` を埋め込む。ホスト: CMake でファイルを読み、生ソースの文字列(`R"kyou(...)kyou"`)の C++ のファイルを生成する。どちらも core から同じ関数(例: `kyou::rules_text()`)で読めるようにする。
- 起動時に読み、ログに 1 行: `kyou-board rules: 4 items, 4 rules, 2 exceptions`。誤りがあれば行ごとに `kyou-board rules: error line N: <理由>` を出し、画面の 4 行目を「ルールに誤り」にする(品目は出さない)。

### 決めること 6: `sim-test` とスナップショット

- `sim-test` の SNTP サーバは固定の時刻 `2026-12-16 15:00:00 JST`(水。今日なし、明日 資源・枝木、4 行目「次の可燃 12/18(金)」)。
  `scripts/lib/sntp_server.py` に固定の時刻の引数を足す(親の調査 2 の `scripts/probe/fixed-time/sntp_fixed.py` と同じ)。
- `sim-test` の順番: hello → 画面の初期化 → 時刻の同期 → 画面の照合(最大 10 回取り直す。同期の前の「時刻を合わせています」から変わるのを待つ)→ `btn press` と LED のログ。
- スナップショット(偽の時計で固定の時刻): `today-tomorrow`(上の時刻)、`unsynced`、`no-items`(今日・明日ともなし)、`three-items`(テスト用のルールで 3 品目)。仮の画面 `placeholder` は Step 5 でやめる。

### 作業計画

| Step | 内容 | マージ条件 | 依存 |
|---|---|---|---|
| 1 | `scripts/run.sh font`(PixelMplus の zip と `lv_font_conv` の版・SHA-256 を固定)、`src/ui/fonts/kyou_font_12.c` と `.chars`、ライセンスの表示(README、U-18) | 追加のみ(まだ画面で使わない) | — |
| 2 | ルールの `short=`・`icon=`、`default.rules` の更新、ファームウェアとホストへの埋め込み(`kyou::rules_text()`)。単体テスト。ADR | 追加のみ(まだ読まない) | — |
| 3 | `kyou::reminder` の表示の部分(`make_view`)と単体テスト(日付の変わり目、未同期、4 行目、3 品目) | 追加のみ | 2 |
| 4 | 画面(`src/ui` で `View` を描く。フォント、アイコン、4 行)、スナップショット、字の単体テスト、ホストの `kyou-host` をこの画面にする | 動作変更(ホストの画面。ファームウェアはまだ仮の画面) | 1, 3 |
| 5 | ファームウェア: `app_main` のループ、ルールの読み込みとログ、この画面。`sim-test` を固定の時刻で照合。仮の画面をやめる | 動作変更 | 4 |
| 6(承認) | wurly200a が実機で画面を見る(アイコンの絵の見直し)。設計書(05・03・08 章)、ADR、ガイド。[REQ-001](../requirements/REQ-001.md) を verified | 文書のみ(アイコンを直すならその変更も) | 5 |

- Step 1 と 2 は互いに依存しないので、並べて出せる。3 以降は前の PR のマージ後に main から切る。
- Step は 6 つで、分割はしない。

### 決めてほしいこと

1. 4 行目は、今日・明日に出ていない品目のうち次の収集がいちばん近いもの(決めること 1 の (a))でよいですか?
2. 文字列はロジック(core)が作り、画面は描くだけ(決めること 3)でよいですか?
3. `sim-test` の固定の時刻を `2026-12-16 15:00:00 JST` にする(決めること 6)でよいですか?

## 要約

今日・明日のゴミの品目を、日本語(漢字 2 文字 + 12×12 のアイコン)で OLED に出せるようになった。日付が変わると描き直し、時刻が合うまでは「時刻を合わせています」を出す。
フォントは PixelMplus 12 から使う字だけの 1bit(生成物をコミット)。ルールのデータはビルド時に埋め込む。ホスト・QEMU・実機で同じ画面で、スナップショットと固定の時刻の `sim-test` で確かめる。

## PR

| Step | PR | マージ条件 |
|---|---|---|
| prompt(親の Step 0 の承認と分割、08a の prompt) | #150 | 文書のみ |
| Step 0 | #151 | 文書のみ |
| Step 1(フォントと `font` のタスク、ADR-0025) | #152 | 追加のみ |
| Step 2(ルールの表示名・アイコンと埋め込み、ADR-0026) | #153 | 追加のみ |
| Step 3(表示のロジック `kyou::reminder`) | #154 | 追加のみ |
| Step 4(画面、スナップショット、ホスト) | #155 | 動作変更(ホストの画面) |
| Step 5(ファームウェア、固定の時刻の `sim-test`) | #156 | 動作変更 |
| Step 6(承認。実機の確認、設計書、写真、[REQ-001](../requirements/REQ-001.md)) | #157 | 文書のみ |

すべて wurly200a がマージ(2026-12-13)。Step 1 と 2 は main から並べて出し(#153 は #152 のあとで rebase し、表示名の字のためにフォントを作り直した)、ほかは前の PR のマージ後に main から切った(積んでいない)。

## REQ 達成状況

| REQ | 結果状態 | 根拠 |
|---|---|---|
| [REQ-001](../requirements/REQ-001.md) | verified | 表示: 実機の OLED(wurly200a が確認、写真 `docs/hw/photos/2026-12-13-01-reminder-screen.jpg`)、`Req001_View.*`、`Req001_Screen.*`。日付の更新: `Req001_View.ChangesAtMidnightJst`、実機で分の描き直し。3 ターゲットで同じ: `snapshot-check`、`sim-test`(固定の時刻で `today-tomorrow.png` と一致)。字: `Req001_Font.*`、`Req001_Screen.EveryShownCharIsInTheFont` |

## 判断と理由

- 日本語は PixelMplus 12 から使う字だけを 1bit にし、生成物をコミット(ADR-0025。wurly200a の同意、#149)。字の足し忘れは単体テストで見つける
- ルールの `item` に `short=`・`icon=`、ルールはビルド時に埋め込む(ADR-0026)
- 文字列は core のロジックが作り、画面は描くだけ(wurly200a の同意、#151 のコメント)。中身を比べて、変わったときだけ描く
- 4 行目は、今日・明日に出ていない品目のうち次の収集がいちばん近いもの(#151 のコメント)
- `sim-test` は SNTP サーバが固定の時刻(2026-12-16 15:00 JST)を返し、画面を照合する(#151 のコメント)。人が見る `sim` は本当の時刻
- ファームウェアは `app_main` をアプリのループにし、新しいタスクは作らなかった。LVGL はそこだけから触る
- 仮の画面(`show_placeholder`)はファームウェアとスナップショットから外した。関数はフレームバッファの単体テストのためだけに残した
- 写真は HEIC から JPEG にし、位置情報などのメタデータを消してからコミットした(元には GPS があった。U-23)

## 設計書・文書の更新

- 更新: `docs/architecture/05-display-input.md`(リマインダーの画面の節)、`03-software.md`(アプリのループとタスク、`src/ui/fonts/`)、`08-build-test-ci.md`(`font`、固定の時刻の `sim-test`)、`09-decisions.md`(ADR-0025、0026)、`docs/hw/wiring.md`(写真)、[REQ-001](../requirements/REQ-001.md)、README の「ライセンス」(PixelMplus)
- 未反映: なし

## 成果物の更新

- 更新: 組み立て・試し方のガイド(`flash-and-try.md` の「5. 試す」を新しい画面に。#156)、設計書 PDF(6 章ほか。Release は `m1`)、ファームウェア(リマインダーの画面)
- 更新しなかったもの: README の先頭(今できること・写真)とマニュアルは、通知と「済み」まで入ってから 08b でまとめて更新する(08a の prompt のとおり)。回路図は変更なし

## 新規提案 REQ

- なし

## 証拠

- Step 6(実機。書き込みとモニタは wurly200a の承認でエージェントが実行、会話、2026-12-13): `kyou-board rules: 4 items, 4 rules, 2 exceptions`、Wi-Fi につながり `kyou-board time: synced 2026-12-13 23:29:11 JST`。ログに SSID もパスワードもない(`.env.local` の値で検索)。`captures/phase08a-board/2026-12-13-monitor.log`(git 管理外)
- wurly200a が OLED で確認(会話、2026-12-13): 画面(「12/13(日) 23:31 / 今日 なし / 明日 なし / 次の可燃 12/15(火)」)・字の読みやすさ・アイコンの絵(スナップショットで)はすべて OK。0 時の切り替わりは実機では見ていない(単体テストで確認)
- 写真: `docs/hw/photos/2026-12-13-01-reminder-screen.jpg`(元は `captures/phase08a-board/IMG_0066.HEIC`。位置情報などのメタデータを消して JPEG にした)
- QEMU: `sim-test` が固定の時刻(2026-12-16 15:00 JST)で `today-tomorrow.png` と一致。1 日ずらすと `differing pixels 11104` で落ちる(#156)

## 問題・学び

- 親の Step 0 で画面の案を実際に描いて見てもらったので、08a の Step 0 は確認だけで済んだ。案の段階で wurly200a が 4 行目の欠けに気づき、配置(行の高さ 14 px)を先に直せた
- 並べて出した 2 つの PR が、設計判断の一覧の同じ場所に行を足して衝突した(#152・#153)。後からの方を rebase で直した(workflow.md §7 のとおり)
- 固定の時刻の `sim-test` は、時刻を 1 日ずらすと落ちることを確かめた(照合が効いていることの確認)

### ハーネスの観点

- PR: 8 本(最大の差分 890 行 = #152。大半は生成したフォントの C。手で書いた最大は 370 行 = #155。積んだ段数の最大 0)
- マージ待ちで止まった回数: 8 回(どれも短い)
- 承認ゲート以外で人の介入が必要だった場面: Step 6 の書き込みとモニタの承認(Step 6 は承認の Step)
- 手順書どおりにいかなかった箇所: なし
- ハーネスに反映したこと: なし
- 反映しなかった改善候補: 生成物で差分が大きくなる PR は、PR の説明に「大半は生成物」と書けば足りる(#152)。workflow.md §7 の目安(400 行)に「生成物は数えない」と書くかは、次に同じことが起きたら考える

## 次フェーズへの申し送り

- 08b(通知と「済み」): `kyou::reminder` の `View`・`DayView` に通知(反転の帯)と「済み」を足す。反転したアイコンは `icon_image(icon, true)` にある。通知の時刻は前の晩 20:00〜24:00、朝 6:00〜9:00、LED は点滅。SW1 = 済み、SW2 = 取り消し(親の Addendum)
- 入力のタスクから画面のループへのイベントの受け渡し(キュー)、UART の `btn2 press` とホストの Backspace を足す。`LedToggle` はやめる
- 通知の設計書の章(U-7)、マニュアル(`docs/manual/README.md`)、README の先頭(今できること・写真)は 08b
- 0 時の切り替わりを実機で見ていない(単体テストで確認済み)。08b の実機の確認で、見られれば見る
