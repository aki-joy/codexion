# Codexion 評価対策

評価シートの項目ごとに、評価者が何をするか・どう答えるか・現状どうなっているかをまとめたもの。
最後に想定質問とライブコーディング(LIFO の recode)の手順を置いている。

---

## 0. 評価の前に

- [ ] 提出先(`origin` = vogsphere)に push 済みで、**空のフォルダに `git clone`** したものでビルド・動作することを確認しておく
- [ ] clone したフォルダで `make` → 警告なし、`make` をもう一度 → 何もビルドされない
- [ ] `norminette` がすべて OK
- [ ] DESIGN.md / review.md を提出物に含めるか決めておく(含めても減点にはならない。含めないなら `git rm --cached`)
- [ ] 評価者が使うスクリプトがあれば、実行前に中身を一緒に確認する(シートの指示)
- [ ] 評価中にファイルを編集するのは、理由を説明して両者が合意したときだけ(シートの指示)

**1 つでも当てはまると 0 点**:コンパイルエラー / segfault などの異常終了 / データ競合 / デッドロック / ログ行の混在 / メモリリーク / グローバル変数 / Norm エラー

---

## 1. 基本項目

| 評価項目 | 評価者がすること | 答え方・根拠 | 状態 |
|---|---|---|---|
| コンパイル | `make` | `-Wall -Wextra -Werror -pthread`。警告なし | ✅ |
| バイナリ名 | `ls` | `codexion` | ✅ |
| 引数 | 引数の数・順番を変えて実行 | 8 個ちょうど。違えば `Error: wrong number of arguments` + usage、終了ステータス 1 | ✅ |
| scheduler | `fifo` / `edf` 以外を渡す | `Error: unknown scheduler: xxx` | ✅ |
| 各 coder が 1 スレッド | コードを読む | `start_threads`(codexion.c)で coder ごとに `pthread_create` | ✅ |
| グローバル変数 | コードを読む | なし。全部 `main` のスタックの `t_sim` に入れて、ポインタを配っている | ✅ |
| README | 中身を確認 | 斜体の 1 行目 + 必須の 5 セクションあり(英語)。日本語版は折りたたみ | ✅ |

### README の必須項目

| 項目 | README の見出し |
|---|---|
| 1 行目の斜体の定型文 | `*This project has been created as part of the 42 curriculum by atajima.*` |
| Description | `## Description` |
| Instructions | `## Instructions` |
| Resources + AI の使い方 | `## Resources` / `### Use of AI` |
| Blocking cases handled | `## Blocking cases handled` |
| Thread synchronization mechanisms | `## Thread synchronization mechanisms` |

※ AI の使い方は口頭でも聞かれる可能性がある。何に使って、何を自分で判断したかを自分の言葉で説明できるようにしておく。

---

## 2. ベンチマークケース

シートの指示:各ケースを複数回実行し、大多数で正しければ OK。境界のケースは、失敗とみなす前に話し合う。

### Easy

| コマンド | 期待 | 結果 |
|---|---|---|
| `./codexion 1 800 200 200 200 10 0 fifo` | take 1 行 → 約 800 で `1 burned out` | `0 1 has taken a dongle` / `800 1 burned out` ✅ |
| `./codexion 5 2000 200 200 200 10 0 fifo` | burnout なし。全員 10 回で自動終了 | 約 6000ms で終了 ✅ |
| `./codexion 5 2000 200 200 200 7 0 edf` | burnout なし。全員 7 回で自動終了 | 約 4200ms で終了 ✅ |

### Less easy

| 確認内容 | 方法 | 結果 |
|---|---|---|
| `./codexion 5 500 200 200 200 10 0 fifo` で約 500 に burnout、**最後の行**、**10ms 以内** | 実行して末尾を見る | `500 1 burned out`(500〜501)が最後の行 ✅ |
| `is compiling` の直前に、同じ coder の `has taken a dongle` がちょうど 2 行 | `5 2000 …` のログ | 3 行を 1 回の `print_lock` でまとめて出力している ✅ |
| 1 行に 2 つのメッセージが混ざらない | ログを見る | 全出力が `print_lock` を通る ✅ |
| 同じ dongle を 2 人が同時に使わない | 隣同士の compiling 区間が重ならないか | `table_lock` の中で `in_use` を確認・更新 ✅ |

ログの確認用ワンライナー:
```sh
# compiling の直前 2 行が同じ coder の take か
./codexion 5 2000 200 200 200 10 0 fifo | awk '{l[NR]=$0; id[NR]=$2; m[NR]=$3" "$4} /is compiling/{ if (m[NR-1]!="has taken" || m[NR-2]!="has taken" || id[NR-1]!=$2 || id[NR-2]!=$2) print "NG line " NR } END{print "checked"}'
```

### Medium

| コマンド | 期待 | 結果 |
|---|---|---|
| `./codexion 5 3000 200 200 200 10 400 fifo` | burnout なしで完走。返却から 400ms 以内に同じ dongle を取らない | 約 14600ms で完走 ✅ |
| `./codexion 5 3000 200 200 200 10 800 fifo` と `edf` | 取得順を比べる。edf では期限の近い coder が先になり得る | 順番の違いは見える。**ただし両方 3000〜7000 付近で burnout する** ⚠️(下記 6.1) |
| 各段階の長さ | compiling → debugging → refactoring の時刻差 | それぞれ 200ms(ずれ 0〜1ms) ✅ |

**cooldown をログで確認する方法**:coder `i` の `is debugging` の時刻(= 返却時刻以前)から、隣の coder(`i-1` か `i+1`)の次の `has taken a dongle` まで、400 以上空いていること。
- ログは「`is debugging` を出してから返却」の順なので、ログ上の差は必ず cooldown 以上になる。

---

## 3. ツール

| 目的 | コマンド | 結果 |
|---|---|---|
| リーク | `valgrind --leak-check=full ./codexion 5 2000 200 200 200 3 0 fifo` | `in use at exit: 0 bytes`、エラー 0 ✅ |
| データ競合・lock 順序 | `valgrind --tool=helgrind ./codexion 5 2000 200 200 200 3 0 fifo` | エラー 0 ✅ |
| データ競合 | `valgrind --tool=drd ./codexion 5 2000 200 200 200 3 0 fifo` | エラー 0 ✅ |
| データ競合 | `cc -Wall -Wextra -Werror -pthread -fsanitize=thread -g *.c -o codexion_tsan` → 実行 | 警告 0 ✅ |

- burnout するケース(`5 500 …`、`5 3000 … 800 …`)、cooldown ありのケース、50 人・200 人のケースでもすべて 0 件を確認済み。
- valgrind 下では動作が遅くなり burnout しやすいが、問題ない。見るのはエラーの件数だけ。
- **tsan が `FATAL: ThreadSanitizer: unexpected memory mapping` で起動しない場合**:最近の Linux カーネルと tsan の相性の問題で、コードの問題ではない。`setarch -R ./codexion_tsan …` で実行する。評価者に聞かれたら説明する。
- helgrind の `suppressed: xxxx` は glibc 内部の既知の報告を valgrind が自動で抑制している数で、エラーではない。

---

## 4. コードの説明(どこに何があるか)

| ファイル | 中身 |
|---|---|
| `codexion.c` | `main`、`start_threads`(起動・join)、`join_coders` |
| `parse.c` / `error_msg.c` | 引数のチェック・エラー表示 |
| `init.c` / `init_coders.c` / `cleanup.c` | 初期化と片付け(途中で失敗しても作った分だけ戻す) |
| `coder.c` | coder スレッド:compile → debug → refactor のループ、1 人用ルート |
| `dongle.c` | dongle の申し込み・待ち・取得・返却 |
| `scheduler.c` | スケジューラ名の解釈、優先度 key の計算、リクエスト作成(**recode はここ**) |
| `heap.c` / `heap_utils.c` | 自作の min-heap(dongle ごとの待ち行列) |
| `monitor.c` | monitor スレッド:burnout と全員達成の検出 |
| `log.c` | ログ出力、停止フラグ |
| `time.c` | 時刻取得、停止フラグを見ながらの sleep |

### 1 回の compile の流れ(説明用)

```
coder_routine
 └─ do_compile
     ├─ request_dongles   deadline を読む → table_lock 中に ticket を取り、両隣の heap に push
     ├─ wait_dongles      0.5ms ごとに table_lock を取って can_take を確認 → 取れたら in_use = 1
     ├─ last_compile_start を更新(state_lock)
     ├─ print_compile_start   take × 2 + compiling を 1 回の lock で出力
     ├─ smart_sleep(t_compile)
     ├─ compile_count++(state_lock)
     ├─ print_log(debugging)  ← ログを出してから
     ├─ release_dongles       ← 返却(available_at = now + cooldown)
     └─ smart_sleep(t_debug)
 └─ do_refactor
```

---

## 5. 想定される質問と答え

### デッドロック・同期

**Q. なぜデッドロックしないのか?**
- 2 本を同時に取るか、1 本も取らない(Hold and wait がない)。1 本持ったまま待つことがないので、「全員が 1 本ずつ持って待つ」状態が起きない。
- dongle の状態は `table_lock` 1 本で守っているので、dongle 同士の lock 順序の問題がない。ほかの lock も順序を固定している(`table_lock → ticket_lock`、`print_lock → stop_lock`、`state_lock` は単独)。

**Q. dongle ごとに mutex を持たせないのはなぜ?**
- 最初はそうしていた。ただ、公平に判断するには「自分の 2 本」と「隣人がすぐ始められるか(隣人のもう 1 本の状態)」を同時に見る必要がある。dongle ごとの mutex だと lock 順序が複雑になり、判断も一貫しなくなった。
- 1 本にしても、lock を持つ時間は確認の一瞬だけ(compile 中は持っていない)なので、性能の問題はない。200 人でも動作確認済み。

**Q. データ競合がないと言える根拠は?**
- 共有して書き換える変数は、必ず対応する mutex の中で読み書きしている(README の表)。
- lock なしで読むのは、スレッド起動前に書いて以後変わらないもの(設定値、開始時刻、coder の id とポインタ)だけ。
- helgrind / drd / tsan で 0 件。

**Q. 条件変数(`pthread_cond_*`)を使わないのはなぜ?**
- 待ちは 0.5ms ごとの polling にしている。cooldown は「時間が経てば取れる」ので、誰かが signal してくれるのを待つより、時間で再確認する方が単純。
- `pthread_cond_timedwait` を使っていたときは、glibc の内部処理で helgrind が報告を出した(誤検知だが、評価では件数で判断される)。polling にして 0 件になった。

**Q. `print_lock` の中で停止フラグを立てるのはなぜ?**
- `burned out` を出したあと、ほかのスレッドが 1 行でも出力すると「最後の行」でなくなる。
- 出力する側は `print_lock` の中で停止フラグを確認してから出すので、`burned out` を出した後は誰も出力できない。

**Q. `has taken a dongle` 2 行と `is compiling` をまとめて出すのはなぜ?**
- 別々に lock すると、間に他の coder の行が入り得る。シートは「compiling の **直前** 2 行が take」であることを確認するので、1 回の lock でまとめて出している。
- 2 本は同時に取っているので、時刻も同じで嘘にはならない。

### スケジューラ

**Q. fifo と edf はどう違う? どこで決めている?**
- dongle ごとの heap に入れる key が違うだけ。fifo は ticket(申し込み順)、edf は `last_compile_start + time_to_burnout`(burnout の期限)。edf で同点のときは ticket で決める。
- `scheduler.c` の `scheduler_key` 1 か所で決めている。heap は「key が小さい方が先」しか知らない。

**Q. ticket とは?**
- 申し込むたびに全体共通のカウンタ(`next_ticket`、`ticket_lock` で保護)から取る番号。全リクエストで一意なので、順序が必ず 1 通りに決まる。

**Q. 待っている隣人を追い越すことがあるのはなぜ? 公平でないのでは?**
- 追い越すのは、その隣人が **今すぐには始められない**(隣人のもう 1 本が使用中か cooldown 中)ときだけ。今すぐ始められる隣人は絶対に追い越さない。
- 追い越さないと、始められない人の後ろで全員が止まり、テーブル全体で 1 人ずつしか compile できなくなった(実測で約 2 倍遅く、cooldown 400 のケースで burnout した)。
- 追い越しても、隣人が始められる時刻は遅くならない(隣人はどうせ待っている)。

**Q. 飢餓(starvation)は起きない?**
- 今すぐ始められる coder のうち一番優先度が高い者は、誰にも譲る必要がないので必ず始められる。全体として必ず前に進む。
- 個々の coder については、「始められる瞬間に、より優先度の高い隣人がいない」ことが必要。fifo / edf では待つほど優先度が上がる(ticket が古くなる / 期限が近づく)ので、待ち続けることはない。

**Q. heap は自作? なぜ heap?**
- 自作(`heap.c` / `heap_utils.c`)。優先度付きキューとして、key が一番小さいリクエストを O(1) で見て、O(log n) で出し入れできる。
- 1 本の dongle を待つのは両隣の 2 人だけなので容量は 2 だが、sift は一般的な heap として正しく書いている。

### 時間・burnout

**Q. burnout の判定は? 10ms 以内に出せる理由は?**
- monitor が約 0.5ms ごとに全員を確認し、`now - last_compile_start >= time_to_burnout` で判定する。
- 確認間隔が 0.5ms なので、遅れは最大でも 1ms 程度。実測で 500 → 500〜501。

**Q. `last_compile_start` の初期値は?**
- スレッド起動前に `sim->start`(開始時刻)を入れている。なので開始から `time_to_burnout` 以内に compile できなければ burnout する。

**Q. sleep の精度は?**
- `smart_sleep` は終了時刻を先に決め、0.5ms ごとに時刻と停止フラグを確認する。`usleep(ms * 1000)` を 1 回呼ぶ方式と違って誤差がたまらず、停止にもすぐ反応する。

**Q. `number_of_compiles_required` を満たしたら、その coder は止まる?**
- 止まらない。全員が満たした時点で monitor が停止フラグを立て、全員が止まる。満たした後も burnout の判定は続く。

**Q. `number_of_compiles_required = 0` のときは?**
- 起動時点で全員が「0 回以上」を満たしているので、何も出力せず即終了する(シートも「即終了してよい」としている)。

**Q. coder が 1 人のときは?**
- dongle が 1 本しかないので compile できない。`has taken a dongle` を 1 回出して待ち、monitor が `time_to_burnout` で burnout を出す。同じ dongle を 2 回取ることはない。

### エラー処理・メモリ

**Q. `pthread_create` が失敗したら?**
- 停止フラグを立て、それまでに起動した coder を join してからエラーを出して終了する。その後 `main` が全部解放する。

**Q. malloc や mutex の init が途中で失敗したら?**
- 何個目まで作ったかを数えておき、作った分だけ逆順に片付けて 1 を返す(`destroy_*(sim, n)` は「先頭から n 個だけ壊す」形)。

**Q. 停止したとき heap にリクエストが残るのは問題ない?**
- 問題ない。停止後は誰も取得しないし、heap は最後に `cleanup_sim` でまとめて free する。

---

## 6. 正直に話す点(境界のケース)

### 6.1 `5 3000 200 200 200 10 800` が burnout する

- シートがこのケースで求めているのは「fifo と edf の取得順の比較」で、burnout しないことは明記されていない。recode の項目でも「実行可能なパラメータなら」と条件が付いている。
- **理由**:dongle 1 本は「compile 200 + cooldown 800 = 1000ms」に 1 回しか使えない。最初に 2 人が同時に compile を始めると、5 人の輪のどこかで次の compile が 3000ms に間に合わなくなる(数え上げで確認済み)。理論上は 1 人ずつずらして始めれば間に合うが、それには「空いているのにあえて取らない」判断が必要で、空いたら取る方式では fifo / edf とも間に合わない。
- 順番の違いはログで比べられる(burnout までに 6〜8 回の取得がある)。

### 6.2 LIFO にすると cooldown ありのケースで burnout する

- 下の 7 章。LIFO の性質によるもので、同期のバグではない。

### 6.3 tsan がこの環境ではそのまま起動しない

- 3 章のとおり `setarch -R` で回避できる。コードの問題ではない。

---

## 7. ライブコーディング:FIFO → LIFO

### 指示の内容(シートより)

- 同じ dongle を複数の coder が待っているとき、**最後に** 申し込んだ coder に渡すように変える。
- 変更前と変更後で、混み合うパラメータ(例:`./codexion 5 3000 200 200 200 10 800 fifo`)を 1 回ずつ実行し、取得順を比べる。
- 合格条件:lifo の取得順が到着順の逆になっていて、それ以外は壊れていないこと(dongle の重複なし、ログの混在なし、実行可能なパラメータでは burnout なし)。
- **ログでごまかさず、スケジューラ / キューのロジックで変えているか** をコードで確認される。

### 変更(3 か所、約 1 分)

`"lifo"` を **追加** する場合:

```c
/* codexion.h */
# define SCH_FIFO 0
# define SCH_EDF 1
# define SCH_LIFO 2          /* ← 追加 */

/* scheduler.c : parse_scheduler */
	if (strcmp(s, "edf") == 0)
		return (SCH_EDF);
	if (strcmp(s, "lifo") == 0)      /* ← 追加 */
		return (SCH_LIFO);
	return (-1);

/* scheduler.c : scheduler_key */
	if (scheduler == SCH_EDF)
		return (deadline);
	if (scheduler == SCH_LIFO)       /* ← 追加 */
		return (-ticket);
	return (ticket);
```

`"fifo"` を lifo に **置き換える** よう言われた場合は、`scheduler_key` の最後を `return (-ticket);` にするだけ(`fifo` という名前のまま LIFO の動作になる)。どちらにするか評価者に確認する。

- 引数チェック(`args_validator`)は `parse_scheduler` を使っているので、`lifo` は自動的に受け付けられる。usage の文言(`error_msg.c`)も直すなら `fifo | edf | lifo` に。
- 変更後:`make` → `norminette scheduler.c codexion.h`。scheduler.c は 3 関数なので Norm の 5 関数制限に余裕あり。

### 説明のポイント

- heap は「key が小さい方が先」というルールしか知らない。`-ticket` にすると、後から来た(ticket が大きい)ほど key が小さくなり、heap の先頭に来る。
- heap、dongle、coder、ログのコードは一切変えていない。スケジューラの判断を `scheduler.c` に集めてあるので、方式の変更はここだけで済む。
- ticket は全体で一意なので、key もまだ全員共通の順序。デッドロックしない理由はそのまま成り立つ(2 本同時に取る / lock は 1 本)。

### 動作の確認

```sh
./codexion 5 3000 200 200 200 10 800 fifo | grep -v taken
./codexion 5 3000 200 200 200 10 800 lifo | grep -v taken
```

- **到着(申し込み)時刻の読み方**:coder の申し込み時刻 ≈ その coder の `is refactoring` の時刻 + `time_to_refactor`。最初の 1 回は全員 0。
- fifo:先に申し込んで待っていた coder から順に `is compiling` になる。
- lifo:後から申し込んだ coder が先に `is compiling` になる。練習で試したときは、直前に compile した coder(1 と 4 など)が続けて取り続け、他の coder が待たされる様子がはっきり出た。
- 実行可能なパラメータの確認:`./codexion 5 2000 200 200 200 10 0 lifo` → burnout なしで完走(5 回中 5 回)。

### LIFO の burnout について聞かれたら

- `5 3000 200 200 200 10 400 lifo` や `3 1000 200 200 200 5 100 lifo` は毎回 burnout する(fifo では完走)。
- **理由**:compile・debug・refactor を終えたばかりの coder が、常に一番新しいリクエストを出す。LIFO はそれを先に通すので、直前に compile した人ほど優先され、ずっと待っている人ほど後回しになる。待ちが重なる条件(cooldown が長いなど)では、古いリクエストの coder が burnout する。
- 「待ちすぎたら優先する」仕組みを入れると、何を基準にするかで EDF や FIFO に近づき、LIFO ではなくなる。なので入れていない。
- 待ちが重ならない条件(cooldown 0 など)では完走する。

### 戻し方

```sh
git checkout -- scheduler.c codexion.h error_msg.c
make
```

**事前に 1 回、変更 → 確認 → 戻す、まで通しで練習しておく。**

---

## 8. ほかに頼まれそうな変更と、触る場所

| 変更内容 | 触る場所 |
|---|---|
| ログの文言を変える | `codexion.h` の `MSG_*` |
| edf の同点のときの決め方を変える(例:id が小さい方) | `heap_utils.c` の `req_less` |
| 新しいスケジューラを足す | `codexion.h` の define + `scheduler.c` の `parse_scheduler` / `scheduler_key` |
| cooldown の扱いを変える | `dongle.c` の `release_dongles`(`available_at` の計算)/ `is_ready`(判定) |
| 追い越しのルールを変える | `dongle.c` の `can_take` |
| 監視・待ち・sleep の間隔を変える | `codexion.h` の `MONITOR_STEP_US` / `WAIT_STEP_US` / `SLEEP_STEP_US` |
| 新しい状態(例:休憩)を足す | `codexion.h` の `MSG_*` + `coder.c` のループ |
| burnout の判定を変える | `monitor.c` の `check_coder` |

**関数が 5 個に達しているファイル**(足すときは新しいファイルが必要):`dongle.c`、`heap.c`、`heap_utils.c`、`log.c`。
新しいファイルを作ったら **Makefile の `SRCS` に足す** のを忘れない。

---

## 9. 当日のチェックリスト(順番)

1. [ ] 空のフォルダに clone → `make`(警告なし)→ もう一度 `make`(relink しない)
2. [ ] `norminette`
3. [ ] グローバル変数がないことをコードで説明
4. [ ] README の 6 項目を見せる
5. [ ] Easy:`1 800` / `5 2000 fifo` / `5 2000 7 edf` を数回ずつ
6. [ ] Less easy:`5 500`(最後の行・10ms 以内)、take × 2 → compiling、混在なし、dongle の重複なし
7. [ ] Medium:`5 3000 400 fifo`(cooldown)、`5 3000 800 fifo / edf`(順番の比較と、burnout の理由の説明)
8. [ ] valgrind(リーク)/ helgrind / drd / tsan
9. [ ] LIFO の recode → 比較 → 戻す
