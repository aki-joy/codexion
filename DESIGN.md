# Codexion 設計方針

実装はこのドキュメントに沿って進める。判断を変えたときはここも更新すること。
※ 提出用の `README.md`(英語必須)とは別。README は最後にこの内容を元に英語で書く。

---

## 0. 評価シートで見られる点と、この設計での対応

評価は「1 つでも当てはまれば 0 点」の項目が多い。どの項目にどの設計で対応しているかを先に整理しておく。

| 評価項目 | 0点になる条件 | この設計での対応 | 該当章 |
|---|---|---|---|
| コンパイル | 警告・エラー | `-Wall -Wextra -Werror -pthread`、Linux でもビルド確認 | 8 |
| グローバル変数 | 可変のグローバルがある | すべて `main` の `t_sim` に入れてポインタで配る | 1 |
| segfault / 異常終了 | 1 回でも起きる | 全戻り値を確認。失敗時は片付けて `return` | 0.2 |
| メモリリーク | free 漏れ | `cleanup_sim` で全部解放。途中失敗時も作った分だけ解放 | 4.7 |
| データ競合 | helgrind / drd / tsan が報告 | 共有変数は必ず対応する mutex の中で読み書き | 6 |
| デッドロック(lock順序) | helgrind / drd が報告 | lock の順序を全体で 1 通りに固定 | 6 |
| ログの混在 | 1 行に 2 つのメッセージ | `print_lock` で出力を直列化 | 4.4 |
| burnout のログ | 最後の行でない / 10ms 超え | `print_lock` の中で stop を立てる。monitor は 0.5ms 間隔 | 4.4, 4.10 |
| compiling の直前 | take 2 行が「直前」にない | take × 2 と compiling を **1 回の lock でまとめて** 出す | 4.4 |
| dongle の重複 | 隣同士が同時に使う | dongle の `in_use` を lock の中で判定・更新 | 3 |
| cooldown | 返却から cooldown 以内に再取得 | `available_at` で判定。ログは「出してから返却」の順 | 3, 4.9 |
| スケジューラ | fifo / edf の順序が違う | dongle ごとの heap。key の決め方を 1 か所に集約 | 3, 4.11 |
| recode(FIFO → LIFO) | スケジューラ側で変更できない | `scheduler.c` だけで変更できる構造にする | 11 |
| README | 必須セクションがない | 12 章の構成で書く | 12 |

### 0.1 共通ルール

- 戻り値:`int` を返す関数は **0 = 成功 / 1 = 失敗(または停止)** で統一する。
- 時間はすべて **ms 単位の `long`** で扱う(`get_time_ms()` が返す値)。
- coder の番号:内部の配列 index は 0 始まり、表示する `id` は 1 始まり(`id = index + 1`)。
- **関数はすべてヘッダにプロトタイプを書く。`static` は使わない。** 関数をどの順番で定義してもよくなる。
- Norm:1 関数 25 行以内、1 ファイル 5 関数まで、引数 4 個まで、変数 5 個まで。`for` / `do while` / `switch` / `goto` / 三項演算子は使わない。インデントはタブ。
- マクロ名の注意:`SCHED_FIFO` は `<pthread.h>` 経由の `<sched.h>` で定義済み。**`SCH_FIFO` / `SCH_EDF` を使う。**
- 使ってよい外部関数(subject v1.5 で確認済み):`pthread_create`, `pthread_join`, `pthread_mutex_init/lock/unlock/destroy`, `pthread_cond_init/wait/timedwait/signal/broadcast/destroy`, `gettimeofday`, `clock_gettime`, `usleep`, `write`, `malloc`, `free`, `printf`, `fprintf`, `strcmp`, `strlen`, `atoi`, `memset`。libft は使用不可。

### 0.2 エラー処理の方針

- C には例外がない。**失敗を見つけた関数がメッセージを出して 1 を返し**、呼び出し側は 1 をそのまま上に返す。`main` は片付けて `return (1)`。
- メッセージは `output_error_msg(msg, arg)` で出す(stderr、`Error: msg: arg`)。`main` 側では重ねて出さない。
- `exit` は許可関数にないので使わない。
- 途中で失敗したら、それまでに作ったものだけを片付ける(何個目まで作ったかを数えておく)。

---

## 1. 全体像

```
main(codexion.c)
 ├─ args_validator   引数パース & バリデーション
 ├─ init_sim         sim / dongles / coders / mutex を初期化
 ├─ start_threads    開始時刻を決めて、coder × N と monitor を起動・join
 └─ cleanup_sim      destroy / free
```

`t_sim` はシミュレーション全体(テーブルそのもの)を表す。`main` のスタックに 1 つだけ置き、そのポインタを全スレッドに配る。グローバル変数の代わり。

| 向き | 何を伝えるか | 手段 |
|---|---|---|
| coder → monitor | `last_compile_start`, `compile_count` | coder の `state_lock` で守った値を monitor が毎周読む |
| monitor → coder | 「止まれ」 | `sim->stop` フラグ(`stop_lock`)。coder は各段階で確認 |
| coder ↔ coder | dongle の空き | `table_lock`(dongle 全体で 1 本)+ dongle ごとの heap(待ち行列) |

---

## 2. ディレクトリ構成

**すべてリポジトリ直下に置く**(`src/` / `include/` は作らない)。subject の提出要件は「Makefile はルート、`*.c` と `*.h` はどのフォルダでもよい」なので、直下で問題ない。

```
codexion/
├── Makefile
├── README.md          提出用(英語)
├── DESIGN.md          このファイル
├── .gitignore         codexion, *.o, obj/, a.out, DESIGN.md
├── codexion.h         構造体・define・全プロトタイプ
├── codexion.c         main / スレッドの起動と join            (引数チェックのみ作成済み)
├── parse.c            引数パース・バリデーション              (作成済み)
├── error_msg.c        エラーメッセージ・usage                 (作成済み)
├── scheduler.c        スケジューラ名の解釈・key の計算・申し込み(recode の対象)
├── init.c             sim 全体・共有 mutex・dongle の初期化   (作成済み)
├── init_coders.c      coder の初期化                          (作成済み)
├── cleanup.c          destroy / free                          (作成済み)
├── time.c             時刻取得、sleep                         (作成済み)
├── log.c              ログ出力、停止フラグ                    (作成済み)
├── heap.c             heap の公開 API                         (作成済み)
├── heap_utils.c       heap の比較・sift                       (作成済み)
├── dongle.c           dongle の要求・待ち・取得・返却
├── coder.c            coder スレッドのルーチン
└── monitor.c          monitor スレッドのルーチン
```

`validation.c` は使っていないので削除済み。`a.out` は git から外し済み。

※ `.gitignore` に `DESIGN.md` が入っているが、ファイル自体は git で追跡済みなので ignore は効いていない。提出物に含めない場合は `git rm --cached DESIGN.md` が必要。

---

## 3. dongle の取得(一番大事なところ)

### 方針:2 本を同時に取る(all-or-nothing)+ 優先度の高い「すぐ取れる」隣人には譲る

dongle の状態(`in_use` / `available_at` / heap)は、**dongle 全体で 1 本の `table_lock`** で守る。自分の 2 本と、隣人の状態を 1 回の lock でまとめて見られるようにするため(理由は下の「変更の経緯」)。

1. **リクエスト発行**(1 回の compile につき 1 回だけ)
   - `state_lock` で deadline(`last_compile_start + t_burnout`)を読んでおく(`table_lock` を取る **前** に)。
   - `table_lock` を取る → `new_request`(4.11)で ticket と key を決める → `first` と `second` の **両方の heap** に同じ `t_req` を push → unlock。
2. **取得待ちループ**(`table_lock` を取って確認 → だめなら unlock して `usleep(WAIT_STEP_US)`)
   - 以下を **すべて** 満たせば取得:
     - 自分の 2 本が両方とも `in_use == 0` かつ `now >= available_at`(= 自分が「すぐ取れる」)
     - 2 本それぞれの heap の先頭が、自分か、**今すぐには取れない** 隣人
   - 取得するとき:両 heap から **自分のリクエストを** 取り除く(`heap_remove`。先頭が隣人のこともあるので `heap_pop` は使わない)、両方 `in_use = 1`。
3. **返却**
   - `table_lock` の中で両方 `in_use = 0`、`available_at = now + t_cooldown`。

cond は使わない。待ちは 0.5ms ごとの polling にした(`pthread_cond_timedwait` の内部で helgrind が誤検知を出すため)。

### 優先度の比較(heap は「小さい方が先」だけを知っている)

`key` が小さい方が先。`key` が同じなら `ticket` が小さい方が先(edf の tie-breaker)。ticket は全体で一意なので、順序は必ず 1 通りに決まる。

| scheduler | key | 意味 |
|---|---|---|
| fifo | `ticket` | 早く申し込んだ人が先 |
| edf | `last_compile_start + t_burnout` | 期限が早い人が先。同じなら早く申し込んだ人 |
| (recode)lifo | `-ticket` | 遅く申し込んだ人が先 |

heap とスケジューラは分けてある。**方式を変えても heap のコードは変えない。**

### なぜデッドロックしないか(README にもそのまま使う)

- **Hold and wait を崩している**:1 本だけ持って待つことがない(2 本同時か 0 本)。
- **dongle 用の mutex は 1 本だけ**:dongle 同士の lock 順序の問題が起きない。
- **liveness**:「すぐ取れる」coder のうち一番優先度が高い者は、誰にも譲る必要がないので必ず取れる。使用中の coder は compile が終われば必ず返却する。→ 全体として必ず前に進む。
- **優先度の扱い**:先頭の隣人が「今すぐ取れる」なら必ず譲る。譲らないのは、隣人がもう 1 本を待っていてどうせ取れないときだけ(そのとき待たせても、隣人は 1 ms も早くならない)。
- **cooldown**:`available_at` で管理。0.5ms ごとの再確認で、時間が来れば取れる。
- **停止の伝達**:sleep も dongle 待ちも 0.5ms 刻みで停止フラグを見るので、全スレッドがすぐ抜けて join できる。

### 変更の経緯(2026/12/14)

1. **最初の案(両方の heap の先頭のときだけ取る)**:先頭の人が隣の dongle を待っていると、その後ろが全員止まる(coder 2 が dongle 1 待ち → dongle 2 の先頭が coder 2 なので coder 3 も待つ → …)。結果、同時に compile できるのが常に 1 人になり、`5 3000 200 200 200 10 400` で burnout した。
2. **1 本ずつ取る案**:直列化は解消したが、dongle ごとに判断するため、別の dongle を先に取りに行っている隣人の古いリクエストが見えず、新しいリクエストに追い越される。cooldown で 2 本が同時に空くタイミングで不公平が出て、やはり burnout した。
3. **今の案**:`table_lock` 1 本で両隣まで一度に見て判断する。

---

## 4. ファイルごとの関数仕様

### 4.1 `codexion.c`(3 関数)

| 関数 | 役割 |
|---|---|
| `int main(int argc, char **argv)` | 全体の流れ |
| `int start_threads(t_sim *sim)` | 開始時刻を決めて coder と monitor を起動し、全員 join する |
| `void join_coders(t_sim *sim, int n)` | 先頭 `n` 人の coder スレッドを join する(起動失敗時の巻き戻しにも使う) |

```
main:
    t_sim sim; memset(&sim, 0, sizeof(sim))
    if args_validator(argc, argv, &sim.cfg)   → return 1
    if sim.cfg.n_compiles == 0                → return 0   (評価シートでも「即終了してよい」とされている)
    if init_sim(&sim)                         → return 1
    ret = start_threads(&sim)
    cleanup_sim(&sim)
    return ret

start_threads:
    sim->start = get_time_ms()
    全 coder の last_compile_start = sim->start      ← スレッド起動「前」に設定
    i = 0
    while i < N:
        if pthread_create(coder_routine, &coders[i]) 失敗:
            エラー表示 → set_stop → join_coders(sim, i) → return 1
        i++
    if pthread_create(monitor_routine, sim) 失敗:
        エラー表示 → set_stop → join_coders(sim, N) → return 1
    join_coders(sim, N)、monitor を join
    return 0
```

25 行に収めるため、join 部分は `join_coders(sim, n)` に分ける。

### 4.2 `parse.c`(3 関数)— 作成済み

| 関数 | 役割 |
|---|---|
| `int args_validator(int argc, char **argv, t_config *configs)` | 個数 → `check_digit` → scheduler → `parse_args` → `n_coders >= 1` |
| `int check_digit(char **argv)` | `argv[1]`〜`argv[7]`:空文字列・数字以外・INT_MAX 超えを拒否 |
| `void parse_args(char **argv, t_config *configs)` | `atoi` で代入 |

**小修正**:scheduler の判定と代入を、`scheduler.c` の `parse_scheduler` に任せる。recode のときに `parse.c` を触らなくて済むようにするため。

```c
/* args_validator の中 */
if (parse_scheduler(argv[8]) < 0)
	return (output_error_msg("unknown scheduler", argv[8]));

/* parse_args の中 */
configs->scheduler = parse_scheduler(argv[8]);
```

### 4.3 `error_msg.c`(2 関数)— 作成済み

| 関数 | 役割 |
|---|---|
| `int output_error_msg(char *msg, char *arg)` | `Error: msg: arg` を stderr に出して 1 を返す(`arg` が NULL なら `Error: msg`) |
| `int print_usage(void)` | usage を stderr に出して 1 を返す(引数の個数エラーのときだけ使う) |

### 4.4 `log.c`(5 関数)— 作成済み

| 関数 | 役割 |
|---|---|
| `int is_stopped(t_sim *sim)` | `stop_lock` を取って `sim->stop` を読む |
| `void set_stop(t_sim *sim)` | `stop_lock` を取って `sim->stop = 1` |
| `void print_log(t_coder *c, char *msg)` | `print_lock` → 停止していなければ 1 行出す → unlock |
| `void print_compile_start(t_coder *c)` | `print_lock` → 停止していなければ **take × 2 と compiling の 3 行** を出す → unlock |
| `void announce_burnout(t_sim *sim, int id)` | `print_lock` → `set_stop` → `burned out` を出す → unlock |

- 時刻は **`print_lock` を取った後で** 取得する(出力順と時刻順を一致させるため)。
- `print_compile_start` を分けた理由:評価シートに「every "is compiling" line is **immediately** preceded by exactly two "has taken a dongle" lines for the same coder」とある。`print_log` を 3 回呼ぶと、その間に他の coder のログが入る可能性がある。1 回の lock で 3 行出せば、間に何も入らない。
- `announce_burnout` は `print_lock` の中で stop を立てる。以後 `print_log` / `print_compile_start` は何も出さないので、**burned out が必ず最後の行になる**。

### 4.5 `time.c`(2 関数)— 作成済み

| 関数 | 役割 |
|---|---|
| `long get_time_ms(void)` | `gettimeofday` → `tv_sec * 1000 + tv_usec / 1000` |
| `void smart_sleep(t_sim *sim, long ms)` | `end = now + ms`。`now < end && !is_stopped(sim)` の間 `usleep(SLEEP_STEP_US)` |

### 4.6 `init.c`(4 関数)/ `init_coders.c`(2 関数)— 作成済み

`init_coders` を 1 関数で書くと 25 行を超えるため、dongle 側と同じ「配列を確保する関数 + 1 個分を初期化する関数」の形に分けた。init.c に入れると 6 関数になるので、coder 側は `init_coders.c` に置く。

| 関数 | ファイル | 役割 |
|---|---|---|
| `int init_sim(t_sim *sim)` | init.c | `init_locks` → `init_dongles` → `init_coders`。どこかで失敗したら、それまでの段階を戻して 1 を返す(1 を返したときは何も残っていないので、main は `cleanup_sim` を呼ばない) |
| `int init_locks(t_sim *sim)` | init.c | `stop = 0`、`next_ticket = 0`。`stop_lock` → `print_lock` → `ticket_lock` → `table_lock` の順で init。`k` 個目で失敗したら `destroy_locks(sim, k)` |
| `int init_dongles(t_sim *sim)` | init.c | `dongles` を N 個 malloc → 各要素を `init_one_dongle`。`i` 番目で失敗したら `destroy_dongles(sim, i)`(i 番目は自分で片付け済みなので `i + 1` ではない) |
| `int init_one_dongle(t_dongle *d)` | init.c | `in_use = 0`、`available_at = 0`、`heap_init(cap 2)` |
| `int init_coders(t_sim *sim)` | init_coders.c | `coders` を N 個 malloc → 各要素を `init_one_coder`。`i` 人目で失敗したら `destroy_coders(sim, i)` |
| `int init_one_coder(t_sim *sim, int i)` | init_coders.c | `id = i + 1`、`sim`、`compile_count = 0`、`last_compile_start = 0`、`first` / `second` を設定 → `state_lock` を init |

- エラーメッセージは、失敗に気づいた関数(mutex の init、malloc、`heap_init`)だけが出す。
- `last_compile_start` の本当の値(`sim->start`)は `start_threads` で入れる。

dongle の割り当て(coder index `i`):

```
first  = &dongles[i]
second = &dongles[(i + 1) % N]
if (i == N - 1)                  ← (i + 1) % N が i より小さくなるのは最後の coder だけ
    first  = &dongles[0]
    second = &dongles[i]
```

結果として、全員が「index の小さい dongle → 大きい dongle」の順で lock する。

- N = 5:1(D0,D1)、2(D1,D2)、3(D2,D3)、4(D3,D4)、5(D0,D4)
- N = 2:1(D0,D1)、2(D0,D1)
- N = 1:`first == second`(D0)。この場合は coder.c の 1 人用ルートで処理する(1 本しかないので compile できない)。

### 4.7 `cleanup.c`(4 関数)— 作成済み

| 関数 | 役割 |
|---|---|
| `void destroy_locks(t_sim *sim, int n)` | global mutex を先頭 `n` 個 destroy(init 失敗時の巻き戻しにも使う) |
| `void destroy_dongles(t_sim *sim, int n)` | 先頭 `n` 個の dongle を `heap_free` → 配列を free |
| `void destroy_coders(t_sim *sim, int n)` | 先頭 `n` 人の `state_lock` を destroy → 配列を free |
| `void cleanup_sim(t_sim *sim)` | `destroy_coders(N)` → `destroy_dongles(N)` → `destroy_locks(4)` |

- `destroy_*` はすべて「先頭から n 個だけ壊す」形にして、init 失敗時の巻き戻しと正常終了の両方で同じ関数を使う。
- 配列の free は `n` に関係なく必ず 1 回行い、free の後は `NULL` を入れる(2 回呼ばれても `free(NULL)` で安全)。
- `cleanup_sim` は、全スレッドの join が終わった後でだけ呼ぶ。

### 4.8 `dongle.c`(5 関数)

| 関数 | 役割 |
|---|---|
| `int request_dongles(t_coder *c)` | deadline を読む → `table_lock` 中に `new_request` → 両 heap に push → `wait_dongles`。取れたら 0、停止したら 1 |
| `int wait_dongles(t_coder *c)` | `table_lock` を取って `can_take`。OK なら両 heap から `heap_remove`、両方 `in_use = 1` で 0。だめなら unlock → 停止なら 1 → `usleep(WAIT_STEP_US)` |
| `int can_take(t_coder *c)` | (`table_lock` 中に呼ぶ)自分が `is_ready`、かつ両 heap の先頭が自分か「`is_ready` でない隣人」 |
| `int is_ready(t_coder *c, long now)` | (`table_lock` 中に呼ぶ)その coder の 2 本が両方 `!in_use` かつ `now >= available_at` |
| `void release_dongles(t_coder *c)` | `table_lock` 中に両方 `in_use = 0`、`available_at = now + t_cooldown` |

```
request_dongles(c):
    lock(state_lock); deadline = last_compile_start + t_burnout; unlock
    lock(table_lock)
    req = new_request(c, deadline)         ← scheduler.c
    push(first->queue, req); push(second->queue, req)
    unlock(table_lock)
    return wait_dongles(c)

wait_dongles(c):
    while (1):
        lock(table_lock)
        if can_take(c): heap_remove ×2; in_use = 1 ×2; unlock; return 0
        unlock(table_lock)
        if is_stopped(sim): return 1
        usleep(WAIT_STEP_US)
```

- 申し込み(ticket と push)は 1 回の compile につき 1 回だけ。
- `is_stopped` は `table_lock` を離してから呼ぶ(lock を重ねて持たない)。
- 「lock 中に呼ぶ」関数には、定義の上にコメントでそう書いておく。
- 停止で抜けた場合、heap に自分のリクエストが残っても問題ない(以後誰も取得しないし、heap は最後にまとめて free される)。

### 4.9 `coder.c`(4 関数)

| 関数 | 役割 |
|---|---|
| `void *coder_routine(void *arg)` | N = 1 なら `solo_routine`。それ以外は停止するまで `do_compile` → `do_refactor` を繰り返す |
| `void *solo_routine(t_coder *c)` | `print_log(TAKE)` → `smart_sleep(t_burnout + 少し)`(停止すれば抜ける)→ return |
| `int do_compile(t_coder *c)` | 下記 |
| `void do_refactor(t_coder *c)` | `print_log(REFACTOR)` → `smart_sleep(t_refactor)` |

```
do_compile(c):
    if request_dongles(c) != 0: return 1
    lock(state_lock); last_compile_start = get_time_ms(); unlock
    print_compile_start(c)                        ← take × 2 + compiling をまとめて出す
    smart_sleep(t_compile)
    lock(state_lock); compile_count++; unlock     ← 完了した時点で数える
    print_log(DEBUG)                              ← ★ ログを出してから
    release_dongles(c)                            ← ★ 返却する
    smart_sleep(t_debug)
    return 0
```

**「ログを出してから返却」の順にする理由**:評価者は「is debugging の時刻 → 隣の has taken a dongle の時刻」の差で cooldown を確認する。

- 返却 → ログの順だと、ログの時刻が返却より後になる。cooldown は守れていても、ログ上は差が cooldown より短く見えることがある。
- ログ → 返却の順なら、`debugging のログ時刻 ≤ 返却時刻`、`返却時刻 + cooldown ≤ 次の取得時刻 ≤ 次の take のログ時刻` なので、ログ上の差は必ず cooldown 以上になる。

### 4.10 `monitor.c`(2 関数)

| 関数 | 役割 |
|---|---|
| `void *monitor_routine(void *arg)` | 停止するまでループ。burnout → `announce_burnout`、全員達成 → `set_stop`。毎周 `usleep(MONITOR_STEP_US)` |
| `int check_coder(t_coder *c, int *all_done)` | `state_lock` で値を読む。burnout なら 1。`count < n_compiles` なら `*all_done = 0` |

```
monitor_routine(sim):
    while (1):
        all_done = 1
        i = 0
        while i < N:
            if check_coder(&coders[i], &all_done): announce_burnout(sim, id); return NULL
            i++
        if all_done: set_stop(sim); return NULL
        usleep(MONITOR_STEP_US)
```

burnout の判定:`get_time_ms() - last_compile_start >= t_burnout`

### 4.11 `scheduler.c`(3 関数)— `parse_scheduler` / `scheduler_key` は作成済み

スケジューラに関わる判断を、すべてこのファイルに集める。**recode で触るのはここ(`parse_scheduler` と `scheduler_key`)とヘッダの define だけ。**

| 関数 | 役割 |
|---|---|
| `int parse_scheduler(char *s)` | `"fifo"` → `SCH_FIFO`、`"edf"` → `SCH_EDF`、それ以外 → `-1` |
| `long scheduler_key(int scheduler, long deadline, long ticket)` | heap に入れる key を返す |
| `t_req new_request(t_coder *c, long deadline)` | (`table_lock` 中に呼ぶ)`ticket_lock` で `ticket = next_ticket++` → `scheduler_key` で key を計算 → `t_req` を作って返す |

`new_request` は ticket を引いて key を決める「並び順を決める処理」なので scheduler.c に置く。lock の順序は `table_lock` → `ticket_lock`。

```c
int	parse_scheduler(char *s)
{
	if (strcmp(s, "fifo") == 0)
		return (SCH_FIFO);
	if (strcmp(s, "edf") == 0)
		return (SCH_EDF);
	return (-1);
}

long	scheduler_key(int scheduler, long deadline, long ticket)
{
	if (scheduler == SCH_EDF)
		return (deadline);
	return (ticket);
}
```

### 4.12 `heap.c`(5 関数)/ `heap_utils.c`(5 関数)— 作成済み

| 関数 | 役割 |
|---|---|
| `int heap_init(t_heap *h, int cap)` | `data = malloc(sizeof(t_req) * cap)`、`size = 0` |
| `void heap_free(t_heap *h)` | `free(data)`、`data = NULL` |
| `int heap_push(t_heap *h, t_req req)` | 満杯ならエラー。末尾に追加して `sift_up(h, size - 1)` |
| `void heap_pop(t_heap *h)` | 空なら何もしない。`data[0] = data[--size]` して `sift_down(h, 0)` |
| `t_req *heap_top(t_heap *h)` | 空なら `NULL`、それ以外は `&data[0]` |
| `int req_less(t_req *a, t_req *b)` | `a->key < b->key` なら 1。同じなら `a->ticket < b->ticket` |
| `void sift_up(t_heap *h, int i)` | 親 `(i - 1) / 2` より小さい間、入れ替えて上へ |
| `void sift_down(t_heap *h, int i)` | 子 `2i+1`, `2i+2` のうち小さい方と比べて、入れ替えて下へ |
| `void swap_req(t_req *a, t_req *b)` | 入れ替え |
| `void heap_remove(t_heap *h, int coder_id)` | その coder のリクエストを探して取り除く(最後の要素で埋めて `sift_down` → `sift_up`)。先頭が自分とは限らないので dongle.c はこちらを使う |

容量は `cap = 2`(1 本の dongle を待つのは両隣の 2 人だけ)。ただし heap 自作が必須条件なので、sift は一般の heap として正しく書く。

---

## 5. ヘッダ `codexion.h` のプロトタイプ

構造体:`t_dongle` から `lock` / `cond` を削除、`t_sim` に `table_lock` を追加。define:`WAIT_STEP_MS` → `WAIT_STEP_US 500`。プロトタイプは、定義しているファイルごとにコメントで区切って並べる(実際の `codexion.h` と同じ内容)。

```c
/* codexion.c */
int		start_threads(t_sim *sim);
void	join_coders(t_sim *sim, int n);

/* parse.c */
int		args_validator(int argc, char **argv, t_config *configs);
int		check_digit(char **argv);
void	parse_args(char **argv, t_config *configs);

/* error_msg.c */
int		output_error_msg(char *msg, char *arg);
int		print_usage(void);

/* scheduler.c */
int		parse_scheduler(char *s);
long	scheduler_key(int scheduler, long deadline, long ticket);
t_req	new_request(t_coder *c, long deadline);

/* init.c */
int		init_sim(t_sim *sim);
int		init_locks(t_sim *sim);
int		init_dongles(t_sim *sim);
int		init_one_dongle(t_dongle *d);

/* init_coders.c */
int		init_coders(t_sim *sim);
int		init_one_coder(t_sim *sim, int i);

/* cleanup.c */
void	destroy_locks(t_sim *sim, int n);
void	destroy_dongles(t_sim *sim, int n);
void	destroy_coders(t_sim *sim, int n);
void	cleanup_sim(t_sim *sim);

/* time.c */
long	get_time_ms(void);
void	smart_sleep(t_sim *sim, long ms);

/* log.c */
int		is_stopped(t_sim *sim);
void	set_stop(t_sim *sim);
void	print_log(t_coder *c, char *msg);
void	print_compile_start(t_coder *c);
void	announce_burnout(t_sim *sim, int id);

/* heap.c */
int		heap_init(t_heap *h, int cap);
void	heap_free(t_heap *h);
int		heap_push(t_heap *h, t_req req);
void	heap_pop(t_heap *h);
t_req	*heap_top(t_heap *h);

/* heap_utils.c */
int		req_less(t_req *a, t_req *b);
void	sift_up(t_heap *h, int i);
void	sift_down(t_heap *h, int i);
void	swap_req(t_req *a, t_req *b);
void	heap_remove(t_heap *h, int coder_id);

/* dongle.c */
int		request_dongles(t_coder *c);
int		wait_dongles(t_coder *c);
int		can_take(t_coder *c);
int		is_ready(t_coder *c, long now);
void	release_dongles(t_coder *c);

/* coder.c */
void	*coder_routine(void *arg);
void	*solo_routine(t_coder *c);
int		do_compile(t_coder *c);
void	do_refactor(t_coder *c);

/* monitor.c */
void	*monitor_routine(void *arg);
int		check_coder(t_coder *c, int *all_done);
```


---

## 6. 共有データのルール(helgrind / drd / tsan 対策)

評価では「コードがスレッドセーフだという説明を鵜呑みにせず、ツールで確認しろ」と指示されている。ツールが報告するのは主に次の 2 つ。

- **データ競合**:mutex なしで、複数スレッドが同じ変数を読み書きしている。
- **lock 順序違反**:A → B の順で取る場所と、B → A の順で取る場所の両方がある(実際にデッドロックしなくても報告される)。

### 6.1 mutex の一覧

| mutex | 守っているもの | 使う人 |
|---|---|---|
| `sim.table_lock` | 全 dongle の `in_use`, `available_at`, `queue` | coder |
| `coder.state_lock` | `last_compile_start`, `compile_count` | その coder, monitor |
| `sim.stop_lock` | `stop` | 全員 |
| `sim.print_lock` | 標準出力 | 全員 |
| `sim.ticket_lock` | `next_ticket` | coder |

### 6.2 lock の順序(これ以外の組み合わせで重ねて取らない)

```
table_lock → ticket_lock
print_lock → stop_lock
state_lock は単独で取る(他の lock を持ったまま取らない、持ったまま他を取らない)
```

### 6.3 mutex なしで読んでよいもの

スレッドを起動する **前に** 書き込み、以後は誰も書き換えないものだけ。

- `sim->cfg`(全設定値)
- `sim->start`
- `coder->id`, `coder->first`, `coder->second`, `coder->sim`
- `sim->dongles`, `sim->coders`(配列のポインタ自体)

`pthread_create` の前に書いたものは、起動されたスレッドから安全に読めることが保証されている。

---

## 7. 引数のバリデーション

| 条件 | 結果 |
|---|---|
| `argc != 9` | エラー + usage |
| 空文字列 | エラー |
| 数字以外の文字(`-`, `+`, 空白, 小数点を含む) | エラー |
| `INT_MAX` を超える | エラー |
| scheduler が不正 | エラー |
| `number_of_coders == 0` | エラー |
| 時間系 = 0 | 受け付ける |
| `number_of_compiles_required == 0` | 受け付けて、スレッドを作らずに即終了 |

評価では「200 人以下」「60ms 以上」でしかテストしないので、上限は設けない。ただし `pthread_create` の失敗は必ず処理する。

---

## 8. Makefile

ファイルはすべて直下に置くので、`src/` / `obj/` は使わないシンプルな形にする(実際の `Makefile` と同じ)。`dongle.c` と `coder.c` は、ファイルを作った時点で `SRCS` に足す。

```make
NAME	= codexion
CC		= cc
CFLAGS	= -Wall -Wextra -Werror -pthread

SRCS	= codexion.c parse.c error_msg.c scheduler.c init.c init_coders.c \
		  cleanup.c time.c log.c heap.c heap_utils.c monitor.c
OBJS	= $(SRCS:.c=.o)

all: $(NAME)

$(NAME): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(NAME)

$(OBJS): codexion.h

clean:
	rm -f $(OBJS)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re
```

- `$(OBJS): codexion.h` で、ヘッダを変えたときに全ファイルが再コンパイルされる。
- `make` を 2 回続けて、2 回目に何もビルドされないことを確認する。
- 評価機は Linux の可能性が高い。**提出前に Linux(Docker でも可)でビルドとテストを通す。**

---

## 9. 実装の順番

| # | やること | 確認方法 | 状態 |
|---|---|---|---|
| 0 | ~~`src/` `include/` に移動~~ → 直下に置くと決定。`a.out` を git から削除、`.gitignore` | — | ✅ |
| 1 | Makefile + parse の小修正 + scheduler.c | 7. の表のケースを全部試す | ✅ |
| 2 | time.c | `smart_sleep(200)` の前後で差がほぼ 200 になるか | ✅ |
| 3 | heap.c + heap_utils.c | テスト用 main で fifo 順、edf 順、同点のケースを確認 | ✅ |
| 4 | init.c + init_coders.c + cleanup.c | スレッドなしで init → cleanup してリークがないか。失敗経路も確認 | ✅ |
| 5 | monitor.c + `start_threads` + 仮の `coder_routine`(何もせず停止を待つ) | 全員が `time_to_burnout` で burnout し、10ms 以内にログが出て、join → cleanup でリーク 0 | ✅ |
| 6 | dongle.c + `new_request`(scheduler.c)+ coder.c | 回数指定で全員が回るか、デッドロックしないか、回数で止まるか | ✅ |
| 7 | 1 人のケース、cooldown、スレッド起動失敗時の処理 | 10. のテストケース | 🔶 10.1 は `800` の 2 ケース以外すべて OK(下記)。起動失敗の経路は未確認 |
| 8 | tsan / helgrind / drd / リーク / Norm | 10. のツール | ✅(Linux。tsan は `setarch -R` が必要) |
| 9 | LIFO の recode を一度練習して戻す | 11. の手順 | ⬜ |
| 10 | README | 12. | ✅(英語。AI の使い方の欄は要確認) |

monitor を dongle / coder より先に作るのは、そうしておくと以後のテストが burnout か回数達成で自動的に終わり、join → cleanup まで通しで確認できるため。

---

## 10. テスト

### 10.1 評価シートの基準ケース(複数回実行して、ほぼ毎回正しいこと)

| コマンド | 期待される動作 |
|---|---|
| `./codexion 1 800 200 200 200 10 0 fifo` | take 1 行のあと、800 付近で `1 burned out` |
| `./codexion 5 2000 200 200 200 10 0 fifo` | burnout なし。全員 10 回で自動終了 |
| `./codexion 5 2000 200 200 200 7 0 edf` | burnout なし。全員 7 回で自動終了 |
| `./codexion 5 500 200 200 200 10 0 fifo` | 500 付近(+10ms 以内)で burnout。**それが最後の行** |
| `./codexion 5 3000 200 200 200 10 400 fifo` | burnout なし。返却から 400ms 以内に同じ dongle が取られていない |
| `./codexion 5 3000 200 200 200 10 800 fifo` と `edf` | 両方完走。取得順が異なり得る ⚠️ 現状は 3000〜7000 付近で burnout する(下記) |

**`800` のケースについて**:dongle 1 本は「compile 200 + cooldown 800 = 1000ms」に 1 回しか使えない。5 人の輪で隣同士が 1000ms ずつずれる必要があるので、理論上の最短周期は 2500ms(< 3000ms なので不可能ではない)。ただし、それを実現するには先を見越して「今は空いていても取らない」判断が必要で、空いたら取る方式(fifo / edf とも)では 3000ms を超えることがある。1ms 刻みのシミュレーションでも、1 本ずつ取る方式・2 本同時に取る方式とも同じ結果だった。

### 10.2 ログで確認すること

- `is compiling` の直前の 2 行が、同じ coder の `has taken a dongle` になっているか。
- 1 行に 2 つのメッセージが混ざっていないか。
- 隣同士(coder `i` と `i+1`、coder `N` と `1`)の compiling 区間が重なっていないか。
- coder `i` の `is debugging` から、隣の coder の `has taken a dongle` まで cooldown 以上空いているか。
- compile / debug / refactor の長さが、それぞれ設定値に近いか。

ログが長いので、余裕があれば確認用のスクリプト(Python など、提出不要)を書くと楽。

### 10.3 ツール

| 目的 | コマンド |
|---|---|
| データ競合 | `CFLAGS` に `-fsanitize=thread -g` を足して実行(提出時は外す) |
| データ競合・lock 順序 | `valgrind --tool=helgrind ./codexion ...` / `valgrind --tool=drd ./codexion ...`(Linux) |
| リーク | `valgrind --leak-check=full ./codexion ...`(Linux)/ `leaks --atExit -- ./codexion ...`(macOS) |
| Norm | `norminette` |

valgrind 系は動作が非常に遅くなるので、burnout が起きても問題ない。見るのはエラーの報告だけ。

### 10.4 自分用の追加ケース

```
./codexion 4 410 200 100 100 10 0 edf          # ギリギリで生き残れるか
./codexion 2 800 200 200 200 5 0 fifo           # 2 人(first/second が逆向きにならないか)
./codexion 200 2000 60 60 60 3 0 edf            # 評価上限の人数
./codexion 4 800 200 200 200 0 0 fifo           # 即終了
```

---

## 11. recode の準備

### 11.1 評価で指定されている recode:FIFO → LIFO

「同じ dongle を待っている coder が複数いるとき、**最後に** 申し込んだ coder に渡す」に変える。評価者は、ログレベルでのごまかしではなく、スケジューラ / キューのロジックで変更しているかをコードで確認する。

**変更は 3 か所**

```c
/* codexion.h */
# define SCH_LIFO 2

/* scheduler.c : parse_scheduler */
if (strcmp(s, "lifo") == 0)
	return (SCH_LIFO);

/* scheduler.c : scheduler_key */
if (scheduler == SCH_LIFO)
	return (-ticket);
```

(fifo を lifo に「置き換える」よう指示された場合は、`"fifo"` の行と `return (ticket)` を書き換えるだけ。)

**説明のポイント**

- heap は「key が小さい方が先」というルールしか知らない。`-ticket` にすると、後から来た(ticket が大きい)ほど key が小さくなり、先頭に来る。
- heap、dongle、coder のコードは一切変えていない。スケジューラの判断が `scheduler.c` に集まっているので、方式の追加はここだけで済む。
- ticket は全体で一意なので、key も全員共通の順序のまま。そのため、デッドロックしない理由(3 章)はそのまま成り立つ。
- 確認:`./codexion 5 3000 200 200 200 10 800 fifo` と `lifo` を比べ、待っている coder の取得順が逆になっていること。

**事前に 1 回練習しておく**:実際に変更 → 動作確認 → `git checkout` で戻す、までやっておく。

### 11.2 他に聞かれそうな変更と、触る場所

| 変更内容 | 触る場所 |
|---|---|
| ログの文言を変える | `codexion.h` の `MSG_*` |
| edf の tie-breaker を変える(例:id が小さい方) | `heap_utils.c` の `req_less` |
| 新しいスケジューラを足す | `codexion.h` の define + `scheduler.c` |
| cooldown の扱いを変える | `dongle.c` の `release_dongles` / `can_take` |
| 監視の間隔を変える | `codexion.h` の `MONITOR_STEP_US` |
| 新しい状態(例:休憩)を足す | `codexion.h` の `MSG_*` + `coder.c` のルーチン |

関数を役割ごとに小さく分けて名前で意味がわかるようにしているので、「どこを変えるか」を即答できるようにしておく。

---

## 12. README に書くこと(提出要件)

- 1 行目(斜体):*This project has been created as part of the 42 curriculum by atajima.*
- **Description**:目的と概要
- **Instructions**:`make`、引数の説明、実行例
- **Resources**:pthread の man、Coffman の条件、EDF、binary heap の資料。AI をどのタスク・どの部分に使ったか
- **Blocking cases handled**:3 章の「なぜデッドロックしないか」、cooldown、1 人のケース、burnout 検知の精度(0.5ms 間隔・10ms 以内)、ログの直列化(take × 2 + compiling をまとめて出す、burned out が最後)
- **Thread synchronization mechanisms**:6 章の mutex 一覧と lock の順序、1 章の通信表。coder と monitor の間で競合をどう防いでいるかの具体例(`state_lock` で `last_compile_start` を守る、`print_lock` の中で stop を立てる、など)
