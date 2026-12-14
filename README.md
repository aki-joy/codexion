*This project has been created as part of the 42 curriculum by atajima.*

# Codexion

## Description

Codexion is a concurrency simulation written in C with POSIX threads.
`N` coders sit around a circular table, and there is one USB dongle between each pair of neighbours, so there are `N` dongles.
To compile, a coder must hold **both** of their neighbouring dongles at the same time.
Each coder repeats this cycle:

```
take 2 dongles -> compile -> release dongles -> debug -> refactor -> (request again)
```

A coder **burns out** if `time_to_burnout` ms pass after the start of their last compile (or after the start of the simulation) before they start compiling again.
The simulation stops in one of two ways:

- A coder burns out. The program prints `burned out` as the last line.
- Every coder has compiled at least `number_of_compiles_required` times.

The rules that make this harder than the classic dining philosophers problem:

- **Dongle cooldown**: after a dongle is released, it cannot be taken again for `dongle_cooldown` ms.
- **Scheduler**: when several coders wait for the same dongle, the order in which they get it follows a policy: `fifo` (first come, first served) or `edf` (earliest burnout deadline first).

Each coder is one thread. A separate monitor thread detects burnout and completion.

## Instructions

### Build

```sh
make        # builds ./codexion
make clean  # removes object files
make fclean # removes object files and the binary
make re     # fclean + all
```

The project compiles with `cc -Wall -Wextra -Werror -pthread` and has no external dependencies.

### Run

```sh
./codexion number_of_coders time_to_burnout time_to_compile time_to_debug \
           time_to_refactor number_of_compiles_required dongle_cooldown scheduler
```

| Argument | Meaning |
|---|---|
| `number_of_coders` | Number of coders and of dongles (at least 1) |
| `time_to_burnout` | ms a coder can go without starting a compile |
| `time_to_compile` | ms a compile takes (both dongles are held) |
| `time_to_debug` | ms spent debugging after a compile |
| `time_to_refactor` | ms spent refactoring after debugging |
| `number_of_compiles_required` | The simulation stops when every coder has compiled this many times (`0` exits immediately) |
| `dongle_cooldown` | ms a dongle stays unavailable after it is released |
| `scheduler` | `fifo` or `edf` |

All numeric arguments must be non-negative integers no larger than `INT_MAX`.
Invalid input prints an error and a usage message to stderr, and the program exits with status `1`.

### Output

Each event is printed as one line: `<timestamp_ms> <coder_id> <message>`.

```
0 1 has taken a dongle
0 1 has taken a dongle
0 1 is compiling
200 1 is debugging
400 1 is refactoring
...
3000 2 burned out
```

### Examples

```sh
./codexion 1 800 200 200 200 10 0 fifo      # a single dongle: burns out at ~800
./codexion 5 2000 200 200 200 10 0 fifo     # finishes, 10 compiles each
./codexion 5 2000 200 200 200 7 0 edf       # finishes, 7 compiles each
./codexion 5 500 200 200 200 10 0 fifo      # infeasible: burns out at ~500
./codexion 5 3000 200 200 200 10 400 fifo   # cooldown 400, finishes
```

### Checking thread safety

```sh
valgrind --tool=helgrind ./codexion 5 2000 200 200 200 3 0 fifo
valgrind --tool=drd      ./codexion 5 2000 200 200 200 3 0 fifo
valgrind --leak-check=full ./codexion 5 2000 200 200 200 3 0 fifo
cc -Wall -Wextra -Werror -pthread -fsanitize=thread -g *.c -o codexion_tsan
./codexion_tsan 5 2000 200 200 200 5 0 edf
```

On some recent Linux kernels, ThreadSanitizer aborts at startup with `unexpected memory mapping`.
If that happens, run it with ASLR disabled: `setarch -R ./codexion_tsan ...`.

## Blocking cases handled

### Deadlock

The classic deadlock happens when every coder holds one dongle and waits for the other one.
Codexion prevents it by breaking two of the Coffman conditions:

- **No hold-and-wait**: a coder takes both dongles in a single atomic step, or none. They never hold one dongle while waiting for the other.
- **No lock-ordering cycle**: all dongle state is protected by a single mutex (`table_lock`), so there is no order between dongle locks to get wrong. The other locks are always taken in the same order (see the next section).

### Starvation and the scheduler

Every request carries a priority key, and each dongle keeps its waiting requests in a min-heap ordered by that key:

| Scheduler | Key | Ties |
|---|---|---|
| `fifo` | request ticket (arrival order) | — |
| `edf` | `last_compile_start + time_to_burnout` | ticket |

The ticket comes from a global counter, so every request has a unique place in the order.
A coder takes both dongles when all of the following are true:

1. Both dongles are free and out of cooldown.
2. In each of the two heaps, the first request is either their own, or belongs to a neighbour who **cannot start right now** because that neighbour's other dongle is busy or cooling down.

Rule 2 avoids a convoy effect.
If a waiting coder blocked everyone behind them even while they could not start themselves, the whole table would compile one coder at a time.
A neighbour who *can* start is never overtaken.

**Progress**: among the coders who can start right now, the one with the highest priority never has to give way, so some coder can always start.
A coder that holds dongles always releases them after `time_to_compile`.

### Dongle cooldown

Each dongle stores `available_at = release_time + dongle_cooldown`, and a dongle is only taken when `now >= available_at`.
A coder prints `is debugging` *before* releasing the dongles, so in the log the gap between `is debugging` and a neighbour's next `has taken a dongle` is always at least the cooldown.

### Burnout detection

The monitor thread checks every coder about every 0.5 ms.
Burnout is reported when `now - last_compile_start >= time_to_burnout`.
The `burned out` line is printed while holding `print_lock`, and the stop flag is set under that same lock.
No other thread can print after it, so it is always the last line, and it appears within a few ms of the deadline.

### Single coder

With one coder there is only one dongle.
The coder takes it, logs it, and waits until the monitor reports burnout.
This case never takes the same lock twice.

### Clean shutdown

Every wait in the program has a time limit and checks the stop flag:
- sleeping is done in 0.5 ms steps;
- waiting for dongles is a poll every 0.5 ms.

After the stop flag is set, all threads return within about a millisecond, the main thread joins them, and every mutex and every allocation is released.
If `pthread_create` fails, the threads that were already started are stopped and joined before cleanup.

### Interleaved output

All output goes through `print_lock`.
The two `has taken a dongle` lines and the `is compiling` line are printed under a single lock, so they are always next to each other.
Nothing is printed after the simulation has stopped.

### A note on the LIFO recode

With a LIFO key (`-ticket`), the most recent request is served first.
A coder who has just finished compiling, debugging and refactoring always makes the newest request, so LIFO favours the coders who need the dongles least.
When requests overlap a lot (for example with a long cooldown), an older request can be pushed back until its coder burns out.
This comes from the policy, not from a synchronization bug.
When requests rarely overlap (for example `5 2000 200 200 200 10 0`), the simulation completes.

## Thread synchronization mechanisms

Only `pthread_mutex_t` is used.
Condition variables are not needed, because every wait is a short poll that also checks the stop flag.

| Mutex | Protects | Used by |
|---|---|---|
| `sim.table_lock` | `in_use`, `available_at` and the request heap of every dongle | coders |
| `sim.ticket_lock` | `next_ticket` (the global request counter) | coders |
| `coder.state_lock` (one per coder) | `last_compile_start`, `compile_count` | that coder, the monitor |
| `sim.stop_lock` | the `stop` flag | all threads |
| `sim.print_lock` | standard output | all threads |

**Lock order** (no other nesting exists, so helgrind and drd find no lock-order violations):

```
table_lock -> ticket_lock
print_lock -> stop_lock
state_lock is never held together with another lock
```

`is_stopped` (which takes `stop_lock`) is always called after `table_lock` has been released.

**Data written before the threads start**: the configuration, `sim.start`, each coder's id and dongle pointers, and the array pointers.
These are written before `pthread_create` and never written again, so they are read without a lock.
Everything else that is shared is only read or written under its mutex.

**No global variables**: all shared state is kept in one `t_sim` structure on `main`'s stack, and every thread receives a pointer to it.

## Resources

- POSIX threads man pages: [pthread_create(3)](https://man7.org/linux/man-pages/man3/pthread_create.3.html), [pthread_mutex_lock(3p)](https://man7.org/linux/man-pages/man3/pthread_mutex_lock.3p.html)
- [Dining philosophers problem (Wikipedia)](https://en.wikipedia.org/wiki/Dining_philosophers_problem): the classic problem this project extends
- [Deadlock: Coffman conditions (Wikipedia)](https://en.wikipedia.org/wiki/Deadlock_(computer_science))
- [Earliest deadline first scheduling (Wikipedia)](https://en.wikipedia.org/wiki/Earliest_deadline_first_scheduling)
- [Binary heap (Wikipedia)](https://en.wikipedia.org/wiki/Binary_heap): the priority queue behind each dongle
- [Valgrind Helgrind manual](https://valgrind.org/docs/manual/hg-manual.html) and [DRD manual](https://valgrind.org/docs/manual/drd-manual.html)
- [ThreadSanitizer documentation](https://clang.llvm.org/docs/ThreadSanitizer.html)

### Use of AI

Claude (Anthropic) was used as an assistant during this project:

- **Design review**: discussing the dongle acquisition strategy, finding the convoy effect in the first design (strict head-of-queue rule), and comparing alternatives with a small timing simulation.
- **Testing**: writing throwaway scripts that check the logs (two takes before each compile, no neighbours compiling at the same time, cooldown respected) and running valgrind, helgrind, drd and ThreadSanitizer.

---

<details>
<summary>日本語版(Japanese version)</summary>

以下は上の英語版と同じ内容の日本語訳です。

## 概要

Codexion は、C と POSIX スレッドで書いた並行処理のシミュレーションです。
`N` 人の coder が円卓に座り、隣り合う 2 人の間に USB dongle が 1 本ずつ置かれています(dongle も `N` 本)。
compile するには、両隣の dongle を **2 本同時に** 持っていなければなりません。
各 coder は次のサイクルを繰り返します。

```
dongle を 2 本取る -> compile -> dongle を返す -> debug -> refactor -> (もう一度申し込む)
```

最後に compile を始めてから(またはシミュレーション開始から)`time_to_burnout` ms 経っても次の compile を始められないと、その coder は **burn out** します。
シミュレーションは次のどちらかで終わります。

- 誰かが burn out する。`burned out` が最後の行として出力される。
- 全員が `number_of_compiles_required` 回以上 compile する。

古典的な「食事する哲学者の問題」より難しくしているルール:

- **dongle の cooldown**:返却された dongle は、`dongle_cooldown` ms の間は取れない。
- **スケジューラ**:同じ dongle を複数の coder が待っているとき、取る順番を `fifo`(先着順)または `edf`(burnout の期限が早い順)で決める。

coder 1 人が 1 スレッドです。別に monitor スレッドが 1 本あり、burnout と全員の達成を検出します。

## 使い方

### ビルド

```sh
make        # ./codexion をビルド
make clean  # オブジェクトファイルを削除
make fclean # オブジェクトファイルとバイナリを削除
make re     # fclean + all
```

`cc -Wall -Wextra -Werror -pthread` でコンパイルします。外部ライブラリは使っていません。

### 実行

```sh
./codexion number_of_coders time_to_burnout time_to_compile time_to_debug \
           time_to_refactor number_of_compiles_required dongle_cooldown scheduler
```

| 引数 | 意味 |
|---|---|
| `number_of_coders` | coder の人数 = dongle の本数(1 以上) |
| `time_to_burnout` | compile を始めずにいられる時間(ms) |
| `time_to_compile` | compile にかかる時間(ms。この間 dongle を 2 本持つ) |
| `time_to_debug` | compile の後の debug にかかる時間(ms) |
| `time_to_refactor` | debug の後の refactor にかかる時間(ms) |
| `number_of_compiles_required` | 全員がこの回数 compile したら終了(`0` なら即終了) |
| `dongle_cooldown` | 返却された dongle が使えない時間(ms) |
| `scheduler` | `fifo` または `edf` |

数値の引数は、0 以上 `INT_MAX` 以下の整数でなければなりません。
不正な入力のときは、エラーと使い方を stderr に出し、終了ステータス `1` で終わります。

### 出力

イベントごとに 1 行、`<タイムスタンプ ms> <coder 番号> <メッセージ>` の形で出力します。

```
0 1 has taken a dongle
0 1 has taken a dongle
0 1 is compiling
200 1 is debugging
400 1 is refactoring
...
3000 2 burned out
```

### 実行例

```sh
./codexion 1 800 200 200 200 10 0 fifo      # dongle が 1 本だけ: 約 800 で burn out
./codexion 5 2000 200 200 200 10 0 fifo     # 全員 10 回 compile して終了
./codexion 5 2000 200 200 200 7 0 edf       # 全員 7 回 compile して終了
./codexion 5 500 200 200 200 10 0 fifo      # 実行不可能: 約 500 で burn out
./codexion 5 3000 200 200 200 10 400 fifo   # cooldown 400、最後まで終了
```

### スレッド安全性の確認

```sh
valgrind --tool=helgrind ./codexion 5 2000 200 200 200 3 0 fifo
valgrind --tool=drd      ./codexion 5 2000 200 200 200 3 0 fifo
valgrind --leak-check=full ./codexion 5 2000 200 200 200 3 0 fifo
cc -Wall -Wextra -Werror -pthread -fsanitize=thread -g *.c -o codexion_tsan
./codexion_tsan 5 2000 200 200 200 5 0 edf
```

最近の Linux カーネルでは、ThreadSanitizer が起動時に `unexpected memory mapping` で止まることがあります。
その場合は ASLR を無効にして実行します:`setarch -R ./codexion_tsan ...`。

## 対処したブロッキングケース

### デッドロック

典型的なデッドロックは、全員が dongle を 1 本ずつ持ったまま、もう 1 本を待つことで起きます。
Codexion では、Coffman の条件のうち 2 つを崩して防いでいます。

- **Hold and wait をしない**:dongle は 2 本を 1 回でまとめて取るか、1 本も取らないかのどちらか。1 本だけ持って、もう 1 本を待つことはない。
- **lock 順序の循環がない**:dongle の状態はすべて 1 本の mutex(`table_lock`)で守っているので、dongle 同士の lock 順序を間違えることがない。ほかの lock も常に同じ順序で取る(次の章を参照)。

### 飢餓とスケジューラ

リクエストにはそれぞれ優先度の key があり、各 dongle は待っているリクエストをその key で並べた min-heap に入れています。

| スケジューラ | key | 同点のとき |
|---|---|---|
| `fifo` | リクエストの ticket(到着順) | — |
| `edf` | `last_compile_start + time_to_burnout` | ticket |

ticket は全体で共通のカウンタから取るので、どのリクエストも順番が 1 通りに決まります。
coder は、次の条件を両方満たしたときに dongle を 2 本取ります。

1. 2 本とも空いていて、cooldown が終わっている。
2. 2 つの heap それぞれで、先頭のリクエストが自分のものか、または **今すぐには始められない** 隣人のもの(その隣人のもう 1 本が使用中か cooldown 中)である。

条件 2 は、待ちが数珠つなぎになるのを防ぐためのものです。
自分が始められないのに後ろの全員を止めてしまうと、テーブル全体で 1 人ずつしか compile できなくなります。
今すぐ始められる隣人を追い越すことはありません。

**進行の保証**:今すぐ始められる coder のうち一番優先度が高い者は、誰にも譲る必要がありません。なので、常に誰かが始められます。
dongle を持っている coder は、`time_to_compile` の後に必ず返却します。

### dongle の cooldown

各 dongle は `available_at = 返却時刻 + dongle_cooldown` を持ち、`now >= available_at` のときだけ取れます。
coder は dongle を返却する *前に* `is debugging` を出力します。そのため、ログ上の `is debugging` から隣人の次の `has taken a dongle` までの間隔は、必ず cooldown 以上になります。

### burnout の検出

monitor スレッドは約 0.5 ms ごとに全員を確認します。
`now - last_compile_start >= time_to_burnout` になったら burnout と判定します。
`burned out` の行は `print_lock` を持ったまま出力し、停止フラグも同じ lock の中で立てます。
その後はどのスレッドも出力できないので、必ず最後の行になり、期限から数 ms 以内に表示されます。

### coder が 1 人の場合

coder が 1 人だと dongle は 1 本しかありません。
その coder は dongle を取ってログを出し、monitor が burnout を報告するまで待ちます。
このケースで同じ lock を 2 回取ることはありません。

### 正常な終了

プログラム中の待ちには、すべて時間の区切りがあり、停止フラグを確認しています。
- sleep は 0.5 ms 刻み。
- dongle 待ちは 0.5 ms ごとの確認(polling)。

停止フラグが立つと、全スレッドが約 1 ms 以内に戻り、main スレッドが join して、すべての mutex と確保したメモリを解放します。
`pthread_create` が失敗した場合は、それまでに起動したスレッドを止めて join してから片付けます。

### ログの混在

出力はすべて `print_lock` を通します。
`has taken a dongle` の 2 行と `is compiling` の行は 1 回の lock でまとめて出力するので、必ず連続して並びます。
シミュレーション停止後は何も出力しません。

### LIFO への recode について

LIFO の key(`-ticket`)にすると、最も新しいリクエストが先に通ります。
compile・debug・refactor を終えたばかりの coder が常に一番新しいリクエストを出すので、LIFO は dongle を一番必要としていない coder を優先することになります。
リクエストの重なりが多いとき(たとえば cooldown が長いとき)は、古いリクエストが後回しにされ続け、その coder が burn out することがあります。
これは方式の性質によるもので、同期のバグではありません。
リクエストがほとんど重ならないとき(たとえば `5 2000 200 200 200 10 0`)は、最後まで終了します。

## スレッド同期の仕組み

使っているのは `pthread_mutex_t` だけです。
待ちはすべて停止フラグも確認する短い polling なので、条件変数は必要ありません。

| mutex | 守っているもの | 使うスレッド |
|---|---|---|
| `sim.table_lock` | 全 dongle の `in_use`、`available_at`、リクエストの heap | coder |
| `sim.ticket_lock` | `next_ticket`(全体共通のリクエスト番号) | coder |
| `coder.state_lock`(coder ごとに 1 本) | `last_compile_start`、`compile_count` | その coder、monitor |
| `sim.stop_lock` | `stop` フラグ | 全スレッド |
| `sim.print_lock` | 標準出力 | 全スレッド |

**lock の順序**(これ以外の重ね方はないので、helgrind と drd は lock 順序違反を報告しません):

```
table_lock -> ticket_lock
print_lock -> stop_lock
state_lock はほかの lock と同時に持たない
```

`is_stopped`(`stop_lock` を取る)は、必ず `table_lock` を離してから呼びます。

**スレッド起動前に書き込むデータ**:設定値、`sim.start`、各 coder の番号と dongle へのポインタ、配列のポインタ。
これらは `pthread_create` の前に書き込み、以後は書き換えないので、lock なしで読みます。
それ以外の共有データは、必ず対応する mutex の中で読み書きします。

**グローバル変数なし**:共有状態はすべて `main` のスタック上の `t_sim` 構造体 1 つにまとめ、各スレッドにはそのポインタを渡しています。

## 参考資料

- POSIX スレッドの man ページ:[pthread_create(3)](https://man7.org/linux/man-pages/man3/pthread_create.3.html)、[pthread_mutex_lock(3p)](https://man7.org/linux/man-pages/man3/pthread_mutex_lock.3p.html)
- [Dining philosophers problem (Wikipedia)](https://en.wikipedia.org/wiki/Dining_philosophers_problem):このプロジェクトの元になった古典的な問題
- [Deadlock: Coffman conditions (Wikipedia)](https://en.wikipedia.org/wiki/Deadlock_(computer_science))
- [Earliest deadline first scheduling (Wikipedia)](https://en.wikipedia.org/wiki/Earliest_deadline_first_scheduling)
- [Binary heap (Wikipedia)](https://en.wikipedia.org/wiki/Binary_heap):各 dongle の優先度付きキュー
- [Valgrind Helgrind manual](https://valgrind.org/docs/manual/hg-manual.html)、[DRD manual](https://valgrind.org/docs/manual/drd-manual.html)
- [ThreadSanitizer documentation](https://clang.llvm.org/docs/ThreadSanitizer.html)

### AI の使用

このプロジェクトでは、Claude(Anthropic)をアシスタントとして使いました。

- **設計の見直し**:dongle の取り方について議論し、最初の設計(両方の待ち行列の先頭でないと取れないルール)で待ちが数珠つなぎになる問題を見つけ、小さなタイミングシミュレーションで代わりの方式を比較した。
- **テスト**:ログを検査する使い捨てのスクリプト(各 compile の前に take が 2 行あるか、隣同士が同時に compile していないか、cooldown を守っているか)を書き、valgrind、helgrind、drd、ThreadSanitizer を実行した。

</details>
