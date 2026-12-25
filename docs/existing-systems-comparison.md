# 既存 OS・分散システムと GAS の比較

対象読者: chitatap  
位置づけ: 一次資料に基づく研究ノート。設計書ではない。仮説は未検証。  
参照した憲章: `docs/project-context.md`  
機械可読な出典一覧: `docs/existing-systems-sources.md`

このノートは、既存機構がすでに解いている問題、GAS 固有で未検証の仮説、前提にしてはならない主張を分けて書く。実装の完成や自己申告を合格としない。

---

## 0. 読み方

各節は次の三つを並べる。

1. **原理**: その仕組みが何を単位にしているか。
2. **既存設計の制約**: 一次資料が明示している適用範囲。
3. **GAS 仮説**: 既存機構を再利用したうえで、まだ実験していない問い。

「すでに解いている」は、論文・規格・公式文書が示した範囲に限る。GAS の AIdentity がそれと同じであるとは書かない。

---

## 1. 三分割

### 1.1 既存技術がすでに解いていること

| 問題 | 通常の機構 |
| --- | --- |
| 同一ホスト上で実行主体を隔離し、資源を割り当てる | プロセスとアドレス空間。MMU による写像と保護 |
| 同一ホスト上で実行を複製し、書き込み後に状態を分ける | `fork` と、実装上の copy-on-write。`MAP_PRIVATE` の意味は POSIX が規定 |
| 同一 OS・同一アーキテクチャで、プロセスやコンテナの実行像を保存し復元する | アプリケーションチェックポイント、BLCR、CRIU、runc checkpoint |
| 決定的な再実行 | 非決定性の記録と再生（rr）。ワークフローのイベント履歴再生（Temporal） |
| 分散した実行主体がメッセージだけで協調する | アクター / メッセージパッシング |
| 切断中に更新された複製が、後で収束する | CRDT と強い結果整合（SEC） |
| 複数ノードが同じ決定に合意する | 合意（Paxos / Raft）。失敗時の進行には追加仮定が要る（FLP） |
| 期限付きの排他・キャッシュ権限 | リース |
| 同一アーキテクチャのクラスタでプロセスを移す | プロセス移行、単一システム像（Sprite, MOSIX）。残余依存が問題になる（V-System） |
| 権限をチケットとして持ち運ぶ | ケーパビリティ |
| OS インスタンス全体を、互換な仮想ハードウェア上で移す | 仮想マシンとライブマイグレーション |
| 失敗後も業務手順を続ける | 耐久実行。スナップショット復元ではなく、履歴の再生が基本 |
| LLM の文脈窓を超えて、外部記憶から関連記録を取り出す | MemGPT の階層記憶、Generative Agents の記憶ストリーム（いずれもアーキテクチャの提案） |

### 1.2 GAS 固有で、まだ検証していない仮説

- AIdentity を、人格や意識を置かずに、**活動の連続性の条件**として定義できる。
- 同じ過去から分岐した実行主体のあいだで、経験を共有・統合する規則を設計できる。その規則は、プロセス複製や CRDT の和集合そのものではない。
- 推論・経験・学習・記憶の連続性は、従来のプロセス像の保存とは別の単位で扱える。
- 異なる CPU、OS、推論モデル、装置をまたぐとき、保存すべきものは「その時点の機械状態」ではなく、活動を再開するために必要な宣言的状態である。
- 複数の活動が一つの AIdentity として振る舞う条件は、プロセス数でもホスト数でもなく、権限・観測・統合規則で書ける。
- GAS-001 のアプリケーション状態の保存・分岐・再開は、上の仮説の入口になる。それは OS プロセスのライブ移行でも、LLM の思考の移行でもない。

### 1.3 前提にしてはならない主張

- 意識や人格がある。
- あるモデルの重み、内部状態、KV キャッシュが、別モデルへそのまま移せる。
- 任意のプロセスを、任意の CPU・OS・装置へライブ移行できる。
- チェックポイントからの複数復元が、一つの主体の継続である。
- CRDT の収束が、経験の意味的統合である。
- 合意が、分割中でも常に進行する。
- ワークフローの Activity 結果の再利用が、学習や記憶の連続である。

---

## 2. 憲章の問いに対する、現時点の答え

答えは定義と制約の整理であり、実験結果ではない。

### 2.1 AIdentity とは何か（人格・意識を置かない）

**定義（研究用、未検証）.**  
AIdentity とは、計算上の活動が「同じ活動の続き」と認められるための条件の束である。条件は、少なくとも次を含む。

- **系譜**: どの過去の活動から続いているか。分岐した場合は、どの分岐か。
- **権限**: どの資源に対して、どの操作が許されているか。権限は LLM の判断に依存しない。
- **持続状態**: 再開に必要な宣言的状態。レジスタやアドレス空間そのものとは限らない。
- **観測上の一貫性**: 操作者から見て、同時に二つの独立した「同じ活動」が矛盾する副作用を出さないこと。
- **統合規則**: 分岐後に経験が分かれたとき、何を共有し、何を捨て、何を併記するか。

この定義は、人間の自己や意識を必要としない。POSIX のプロセス ID とも一致しない。プロセス ID は、そのプロセスの生存期間のあいだだけ一意である（IEEE / The Open Group, POSIX.1-2017, §3.300）。活動の連続性は、その寿命より長く続きうる。

Lamport は、プロセスを「あらかじめ全順序が付いた事象の列」と置いた（Lamport, 1978）。この抽象は因果の記述に使える。ただし、事象列が一つであることは、活動が一つの AIdentity であることまでは意味しない。分岐後は事象列が二つになる。

### 2.2 同じ過去から分岐し、異なる経験を積んだあと、情報をどう共有・統合するか

既存機構は、分岐そのものと、あとからの機械的な合成を分けて扱う。

- `fork` は、呼び出し時点の複製を作る。その後の `MAP_PRIVATE` への書き込みは、親と子で互いに見えない（POSIX.1-2017, `fork()`）。共有されるのは、同じオープンファイル記述など、規格が共有と定めた資源である。分岐後の私的状態は、自動では統合されない。
- CRDT は、状態の和（join）が可換・冪等・結合的であるとき、複製が同じ状態へ収束することを保証する（Shapiro ら, 2011, 定義と十分条件）。これは、半束上で単調に増えるデータの収束である。経験の意味、矛盾する判断、取り消すべき結論の扱いは、その数学の外側にある。
- 合意は、更新を一つの全順序に載せる（Lamport 2001; Ongaro and Ousterhout 2014; Schneider 1990）。分岐した二つの経験を「両方残す」用途には向かない。一つの決定に揃える用途に向く。
- メッセージパッシングは、分岐後の主体が記録を送り合う経路を与える（Hewitt, Bishop, and Steiger, 1973）。何を送り、受け取った側がどう自分の状態を変えるかは、アクターの契約であり、輸送の問題ではない。

**GAS 仮説.**  
分岐後の統合は、少なくとも三層に分ける必要がある。

1. 共有してよい記録（観測、入力、確定した成果）
2. 排他が必要な権限と副作用（同時に二つの実行が同じ操作を確定してはならないもの）
3. 併記のまま残す経験（矛盾を消さず、後の判断材料にする）

どの層に何を置くかは未検証である。CRDT や合意は部品になりうるが、統合規則そのものではない。

### 2.3 エージェントの推論・経験・学習・記憶を、従来のプロセスと同一視してよいか

同一視してはならない。プロセスは、活動を載せる実行容器である。

POSIX.1-2017 は、生きたプロセスを「アドレス空間と、その中で実行する一つ以上のスレッドと、それらのスレッドに必要なシステム資源」と定義する（§3.210）。プロセス ID、資格情報、ファイル記述子などは、その容器に付く。

推論・経験・学習・記憶は、アプリケーションがアドレス空間、ファイル、外部記憶に置く状態である。容器を保存しても、それらが「活動の記憶」として意味を保つとは限らない。逆に、容器が消えても、宣言的状態と履歴が残れば、活動の続きを別の容器で再開できる場合がある。Temporal は、ワーカーのメモリを復元せず、イベント履歴を再生してワークフロー状態を組み直す（Temporal Technologies, Durable Execution; Workflows）。これは、持続する実行単位と OS プロセスが別物であることの既存例である。

LLM を載せる場合も同じ区別が要る。MemGPT は、文脈窓を主記憶、外部ストアをディスクに見立て、関数呼び出しで出し入れする（Packer ら, 2023/2024）。Generative Agents は、経験を自然言語の記憶ストリームとして保持し、検索して文脈へ載せる（Park ら, 2023）。いずれも、持続する対象は外部の記録と制御手順であり、ある推論呼び出しの内部テンソルではない。

**GAS 仮説.**  
活動の連続性の単位は、プロセスでもモデル呼び出しでもなく、AIdentity の宣言的状態と権限である。プロセスは、その時点の実行手段である。この仮説は、GAS-001 の「定義した処理点での保存」が、プロセス像の保存と区別できるかを測る入口になる。

### 2.4 異なる CPU・OS・推論モデル・装置をまたぐとき、活動の連続性のために何を保存し継承するか

既存の移行機構が保存するのは、機械に依存した実行像である。

- Sprite のプロセス移行は、「同じアーキテクチャの宛先機械」へ実行地点を移すこととして定義されている（Douglis and Ousterhout, 1991）。
- CRIU は Linux 上で、`/proc` と `ptrace` を使ってプロセス木を凍結し、レジスタ、メモリ写像、ファイル記述子などをイメージへ書く（CRIU, Checkpoint/Restore）。復元後に変わりうる値（名前空間 ID、ソケットの `st_ino`、プロセス開始時刻など）もある（CRIU, What can change after C/R）。ハードウェア装置を開いているタスクは、一般にはダンプできない（CRIU, What cannot be checkpointed）。
- QEMU の保存・復元は、同じ装置構成のゲストを前提にする。ライブマイグレーションは、状態転送の大部分をゲスト実行中に行い、最後だけ止める（QEMU Project, Migration framework）。マシンタイプが一致しなければ移行は想定されない（QEMU Project, Backwards compatibility）。CPU モデルも、ホスト間で互換な基準に揃える必要がある（QEMU Project, CPU model configuration）。
- Clark らのライブマイグレーションは、同一データセンタ内の OS インスタンスを対象にし、広域移行とローカルブロック装置の移行は当時の実装範囲外だった（Clark ら, 2005）。

したがって、異種ホストをまたぐ連続性のために既存機構がそのまま使える、とは言えない。

**保存すべきものの作業仮説（未検証）.**

異種環境で継承すべきなのは、次のような機械非依存の記述である。

- 活動の系譜と分岐識別子
- 宣言的な進行状態（どこまで終わったか、次に何をするか）
- 入力と、外部へ出した副作用の記録
- 権限と、その権限の期限・取り消し状態
- 経験として残す記録と、その統合規則の版
- 検証用の要約（チェックポイントがどの入力・どの版に対応するか）

継承してはならないもの、または継承できる保証がないもの。

- レジスタ、ページテーブル、カーネルオブジェクト（同一 ISA・同一 OS ABI のときだけ意味を持つ）
- 開いた装置、実 X サーバ接続、ホスト固有の名前空間 ID
- ある推論モデルの重み、KV キャッシュ、乱数状態を、別モデルの内部状態として載せ替えること
- プロセス ID やコンテナ ID（ホスト内でしか一意でない。OCI Runtime Specification は、コンテナ ID のホスト間一意性を要求しない）

GAS-001 は、このうち「宣言的状態の保存と再構成」だけを、同一環境・決定的プログラムで測る。異種移行は測らない。

### 2.5 複数の活動が、どのような条件で一つの AIdentity として機能するか

既存機構は、複数実行を一つのサービスに見せる条件を、用途ごとに持っている。

- 状態機械複製は、同じ初期状態から同じ要求を同じ順で処理すれば、複製の出力を一つのサービスとして扱える、という条件を与える（Schneider, 1990）。
- リースは、権限に期限を付け、保持者が期限切れ後に古い権限で振る舞わないようにする（Gray and Cheriton, 1989; Burrows, 2006）。
- ケーパビリティは、権限を偽造困難なチケットとして渡す（Dennis and Van Horn, 1966; Saltzer and Schroeder, 1975）。
- Sprite は、移行後もホーム機械上のプロセスとして見える、という観測上の透明性を目標にした（Douglis and Ousterhout, 1991）。

これらは、一つの AIdentity の十分条件ではない。複製が同じ出力を出すことと、分岐した経験を持つ複数活動が一つの活動であることとは、別の条件である。

**GAS 仮説（未検証）.**  
複数活動が一つの AIdentity として機能するのは、少なくとも次が同時に成り立つときである。

1. 同じ系譜識別子を共有し、分岐している場合はその分岐が記録されている。
2. 排他が必要な副作用について、同時に有効な権限保持者が高々一つである（リースや合意で実現しうる）。
3. 操作者から見た観測が、矛盾する確定結果を同時に出さない。端末を切り替えても、作業が複製されない（GAS-001 の次段階の問い）。
4. 分岐後の経験は、統合規則に従って共有・併記され、片方の実行がもう片方の状態を黙って上書きしない。
5. 権限・隔離・監査・停止は、推論の自己申告に依存しない。

この条件の各項は、GAS-001 だけでは測れない。GAS-001 が測れるのは、保存状態の拒否と、分岐後の状態非干渉までである。

---

## 3. 機構ごとの原理、制約、GAS との関係

### 3.1 プロセスとアドレス空間

**原理.**  
実行中の計算を、専用のアドレス空間と資源の束として扱う。スレッドはプロセス内の制御の流れであり、静的変数やヒープは同一プロセスのスレッドから見える（POSIX.1-2017, §3.404）。アドレス空間は、プロセスまたはそのスレッドが参照できる記憶位置である（§3.5）。ハードウェア側では、セグメントとページングが線形アドレスを物理記憶へ写し、タスク間の干渉を制限する（Intel SDM Volume 3A, Chapter 3）。

**解いていること.**  
同一ホスト上の隔離、保護、スケジューリングの単位。

**解いていないこと.**  
プロセスの寿命を超えた活動の同一性。異種ホストへの像の移植。分岐後の経験統合。プロセス ID は再利用されうる。

**GAS.**  
プロセスは実行手段として使う。AIdentity の定義には使わない。

### 3.2 fork と copy-on-write

**原理.**  
`fork()` は、呼び出しプロセスの複製を作る。子は新しいプロセス ID を持ち、親のファイル記述子の写しを持つが、それらは同じオープンファイル記述を指す。`MAP_PRIVATE` 写像は、`fork` 前の変更は子から見え、`fork` 後の変更は互いに見えない（POSIX.1-2017, `fork()`）。Linux では copy-on-write で実装され、`fork` 直後に全ページを複製しない（Linux man-pages, `fork(2)`, 6.20, 2026）。copy-on-write は規格の要求ではなく、実装の最適化である。

**解いていること.**  
同一時点からの独立した実行。書き込み後の私的状態の分離。

**解いていないこと.**  
分岐後の自動統合。子が親のファイルロックを引き継がないことなど、規格が複製しない資源がある。マルチスレッドからの `fork` は、呼んだスレッドだけが子に残る。

**GAS.**  
GAS-001 の「保存状態を A と B として再開する」は、意味としては分岐に近い。ただし GAS-001 は、ファイルからの再構成であり、稼働中プロセスの `fork` ではない。分岐後に互いに状態を壊さないことは測れる。統合は測れない。

### 3.3 チェックポイント / 再起動（アプリケーション、BLCR、CRIU）

**原理.**  
途中状態を安定記憶へ書き、失敗後にそこから再開する。メッセージパッシング系では、チェックポイント方式とログ方式があり、一貫した大域状態の回復が問題になる（Elnozahy, Alvisi, Wang, and Johnson, 2002）。

BLCR は、HPC 向けのシステムレベルチェックポイントである。アプリケーションレベルは、アプリ固有の知識で保存量を減らせる。システムレベルは、ソースを変えずに先取りできる、というのが BLCR 論文の整理である（Hargrove and Duell, 2006）。対象は Linux クラスタのバッチ計算であり、異種 ISA 間の活動移行ではない。

CRIU は、Linux 上でプロセスまたはコンテナを凍結し、ディスク上のイメージから、凍結時点と同じように再開することを目標にする（CRIU, Main Page; Checkpoint/Restore）。`--leave-running` でダンプ後も走らせると、イメージと外部資源が食い違い、復元が失敗しうる（CRIU, Advanced usage）。

**解いていること.**  
同一 OS 系での、実行像の保存と復元。障害回復、スナップショット、条件付きの移行。

**解いていないこと.**  
任意装置、任意 OS、任意 CPU への復元。ダンプ後に走り続けた実行との整合。アプリケーションが「何を経験とみなすか」。破損イメージや、別入力で取ったイメージの拒否は、アプリ側の検証がなければ保証されない。

**GAS.**  
GAS-001 は、アプリケーション状態の保存と再構成である。CRIU 型のプロセス全体ダンプより狭い。狭いことは欠点ではなく、憲章が区別している。拒否条件（異なる入力、破損）は、GAS-001 が直接測れる。

### 3.4 決定的再生

**原理.**  
CPU の計算はおおむね決定的である。非決定性の源（システムコール結果、非同期事象、スケジューリング）を記録し、再生時に同じ値を返すと、ユーザ空間のメモリとレジスタを一致させられる（O'Callahan ら, 2017, rr）。rr は、再生時にカーネル状態の多くを再現せず、ユーザ空間から見える効果だけを返す。

**解いていること.**  
同一ハードウェア・同一 OS 上での、記録した実行の再演。デバッグ。

**解いていないこと.**  
新しい入力での継続。分岐後の二つの未来を一つの経験へまとめること。異種装置での再生。rr 自身が、記録と再生の一致は CPU と OS が特定の制約を満たす場合に限ると述べている。

**GAS.**  
決定的プログラムの対照実行（同じ入力なら中断なしの実行と一致する）は、rr と同じ種類の問いを、はるかに小さい範囲で問う。GAS-001 は、完全なシステムコール記録までは要求しない。宣言的チェックポイントと入力だけで足りるかを見る。

### 3.5 アクターとメッセージパッシング

**原理.**  
計算を、メッセージを送り合うアクターの振る舞いとして定義する。データ構造、関数、プロセスは、メッセージ送信の特殊例として扱える（Hewitt, Bishop, and Steiger, 1973）。Agha は、この模型に構文と表示的モデルを与えた（Agha, 1986）。

**解いていること.**  
共有メモリを前提にしない並行と分散。局所状態の隠蔽。位置に依存しない相互作用の設計単位。

**解いていないこと.**  
アクターが落ちたあとの状態の永続化。分岐した二つのアクターを一つの同一性へ戻す規則。メッセージが一度だけ届くこと、順序が保たれることは、模型の外側の輸送の問題である。

**GAS.**  
複数装置上の活動の協調単位として参照できる。AIdentity をアクター一つと同一視する必要はない。一つの AIdentity が、複数アクターとして動く可能性は仮説として残る。

### 3.6 CRDT と複製状態

**原理.**  
結果整合の下で、各複製が遠隔同期なしに更新を受け付ける。強い結果整合（SEC）では、同じ更新を受け取った複製が同じ状態になる。状態ベース CRDT では、merge が可換・冪等・結合的な join であることが十分条件の一つである（Shapiro, Preguiça, Baquero, and Zawirski, 2011, INRIA RR-7687）。

**解いていること.**  
切断や遅延があっても、定義したデータ型の複製が収束すること。カウンタ、集合、グラフなど、型ごとに意味が設計されているもの。

**解いていないこと.**  
任意のアプリケーション状態の意味的マージ。強い一貫性が必要な排他。経験の「どちらが正しいか」。収束した値が、利用者が望む統合結果であること。

**GAS.**  
分岐後に共有してよい記録の入れ物としては候補になる。統合規則を CRDT に丸投げしてはならない。

### 3.7 分散合意とリース

**原理.**  
合意は、提案された値のうち一つだけが選ばれることを保証する（Lamport, Paxos Made Simple, 2001）。Raft は、複製ログを管理し、multi-Paxos と同等の結果を、理解しやすい分解で得る（Ongaro and Ousterhout, 2014）。状態機械複製は、合意した要求列を各複製が同じ順で処理する（Schneider, 1990）。

完全に非同期で、一つのプロセス停止があり、故障検出も同期時計もない場合、合意プロトコルは停止しない実行を持ちうる（Fischer, Lynch, and Paterson, 1985）。実用系は、タイムアウトや故障検出などの追加仮定の上で進行する。

リースは、限られた期間だけ権限を与える。キャッシュ整合では、サーバはリース期間中、保持者の承認なしに対象を書かない（Gray and Cheriton, 1989）。Chubby は、マスタリースとセッションリースを使い、期限を過去へ戻さない（Burrows, 2006）。

**解いていること.**  
一つの決定、一つのログ順序、期限付きの排他。

**解いていないこと.**  
分割中の常時進行。経験の併記。リース期限中でも、時計仮定が破れたときの正しさは、実装の時計仮定に依存する。

**GAS.**  
「同時に二つの実行が同じ副作用を確定しない」条件の部品になる。AIdentity そのものを合意ログと同一視する根拠はない。

### 3.8 単一システム像とプロセス移行

**原理.**  
複数機械を、一つのシステムの像として見せ、負荷に応じてプロセスを移す。Sprite は、ホーム機械を基準に透明性を定義し、移行後も同じプロセス ID で見えることを目標にした。移行先は同じアーキテクチャである（Douglis and Ousterhout, 1991）。残余依存（移行後も元ホストのサービスに頼ること）は、性能と故障耐性を損なう。

V-System の論文は、プログラム状態をアドレス空間か大域サービスに置き、局所サーバ上の状態を残さない、という原則を述べた（Theimer, Lantz, and Cheriton, 1985）。一時ファイルの所在を確実に検出できない、とも書いている。

MOSIX は、クラスタを仮想的な単一機械 UNIX として統合し、プロセス移行で負荷分散する（Barak, Guday, and Wheeler, 1993; Barak and Wheeler, 1989）。

**解いていること.**  
同質クラスタ内での、実行地点の移動と、利用者から見た位置の隠蔽。

**解いていないこと.**  
異種 CPU・異種 OS への移行。LLM 状態の移行。ホーム機械やファイルサーバが落ちたあとの完全な独立性（残余依存が残る設計の場合）。

**GAS.**  
「どこでも使える」目標の先例ではある。ただし先例が解いたのは、同質ノード上のプロセス位置である。GAS が問う異種連続性とは範囲が違う。

### 3.9 ケーパビリティセキュリティ

**原理.**  
計算は、C-list が定める保護領域の中で進む。ケーパビリティは、対象へのポインタと、許された操作を含む（Dennis and Van Horn, 1966）。Saltzer and Schroeder は、ケーパビリティを「提示されたとき、その対象への権限の証拠になる偽造困難なチケット」と定義した（1975）。Miller, Yee, and Shapiro は、ACL との形式的同等、閉じ込め不能、取り消し不能、という三つの通説を、モデルを分けて検討した（2003）。

**解いていること.**  
最小権限、権限の委譲、混乱した代理人問題の緩和（オブジェクトケーパビリティの場合）。

**解いていないこと.**  
活動の記憶や経験の連続性。POSIX の capability 機構は、オブジェクトケーパビリティ模型そのものではない（Miller ら, 2003 が性質の差を論じている）。

**GAS.**  
権限・隔離・停止を LLM 判断に依存させない、という憲章の要求に直接関係する。AIdentity が装置をまたぐとき、継承すべきものの中心は、機械像より権限である、という仮説を支える。仮説であり、GAS-001 では権限機構までは作らない。

### 3.10 仮想マシンとライブマイグレーション

**原理.**  
仮想マシンは、実機械の効率的で隔離された複製である。VMM は、同等な環境、効率、資源制御を持つ（Popek and Goldberg, 1974）。ライブマイグレーションは、メモリページを反復転送し、最後に止めて残りを送り、宛先で再開する（Clark ら, 2005）。QEMU は、装置ごとに状態を保存・復元し、構成が一致するゲストの移行を支える（QEMU Project）。

**解いていること.**  
互換な仮想ハードウェアを前提にした、OS インスタンス全体の移動。接続やアプリ状態を、ゲストから見て保つこと。

**解いていないこと.**  
ゲストが見ている CPU アーキテクチャが違うホスト間の、稼働中状態の転送。装置パススルーなど、ホストに縛られた資源。推論モデル内部状態の可搬性。VM を移せば AIdentity が移る、という含意。

**GAS.**  
異種環境の本命機構ではない。同一アーキテクチャ上で「実行環境ごと動かす」既存解として位置づける。憲章は、任意のライブ移行がすでに動くと仮定するな、と明示している。

### 3.11 コンテナチェックポイント

**原理.**  
OCI Runtime Specification は、コンテナの状態（ID、status、pid、bundle）と、create / start / kill / delete を定める。ID はホスト内で一意であればよく、ホスト間の一意性は要求されない。チェックポイント操作は、この中核仕様の必須操作ではない。

runc は CRIU を呼び、稼働中コンテナの状態をイメージへ保存し、あとから復元する（runc-checkpoint(8), runc-restore(8)）。対象は Running または Paused のコンテナである。復元は新しいインスタンスを作る。

**解いていること.**  
Linux コンテナの、プロセス群と名前空間を含む凍結と再開。

**解いていないこと.**  
仕様がホストをまたぐ同一性を与えること。異種アーキテクチャへの復元。アプリケーションが宣言した活動状態と、コンテナ像との対応。

**GAS.**  
実用プロトタイプが Linux 上で動くなら、将来の部品候補にはなる。GAS-001 の範囲ではない。

### 3.12 耐久実行とワークフローエンジン

**原理.**  
耐久実行は、操作の状態と進行を保持し、失敗後に続きから再開する（Temporal Technologies, What is Durable Execution?）。Temporal は、各段をイベント履歴に追記する。ワーカーが止まると、別のワーカーが履歴を再生して、局所変数を含む状態を組み直す。完了済みの段は再実行せず、記録した結果を使う。

再生が成り立つには、同じ履歴に対して同じ決定をしなければならない。履歴に残っていない時刻、乱数、外部呼び出しは、再生時に食い違う（Temporal Technologies, Workflows）。外部作用は Activity に閉じ込め、結果だけを履歴に残す。LLM 呼び出しも Activity の例として挙げられている。履歴には件数と大きさの上限があり、超えると実行が終了する（Temporal Technologies, Events and Event History）。

**解いていること.**  
手順の進行を、プロセスやホストの寿命から切り離すこと。決定的な制御コードと、非決定的な外部作用の分離。

**解いていないこと。**  
Activity の内部状態（途中の推論、学習中の重み、KV キャッシュ）の保存。履歴再生は、モデル内部を復元しない。分岐した二つのワークフロー実行の経験統合。履歴上限を超えた長期記憶。

**GAS.**  
「活動の連続性は、プロセス像ではなく、宣言的進行と記録で持てる」という仮説の、最も近い既存例である。ただし Temporal のワークフロー実行は、GAS の AIdentity ではない。GAS-001 は、履歴再生ではなく、定義点のスナップショット再構成を測る。どちらが活動の単位に適するかは、実験後の問いである。

### 3.13 LLM エージェントの記憶（アーキテクチャのみ）

ここでの主張は、論文が書いた構成に限る。重みや KV キャッシュがモデル間で移せる、とは書かない。

**MemGPT**（Packer, Wooders, Lin, Fang, Patil, Stoica, and Gonzalez, 2023; HTML 版 2024）.  
文脈窓を制約資源とみなし、主文脈と外部文脈の階層を置く。主文脈はシステム指示、作業文脈、FIFO キュー。外部文脈は、会話の呼び戻し用ストアと、検索可能な保管庫。LLM が関数呼び出しで出し入れする。持続するのは外部ストア上のテキストと、制御手順である。

**Generative Agents**（Park, O'Brien, Cai, Morris, Liang, and Bernstein, 2023）.  
経験を自然言語の記憶ストリームに残す。検索は、新しさ、重要度、関連度で記録を選び、文脈へ載せる。内省は、最近の記憶からより高い水準の記述を作る。

**解いていること.**  
文脈窓より長い記録を、外部に置き、必要なとき取り出す、というソフトウェア構成。

**解いていないこと.**  
モデルを替えたあとも同じ内部計算が続くこと。重み・活性・KV キャッシュの可搬性。記憶ストリームが正しいこと。分岐した二つのエージェントの記憶統合。意識や人格。

**GAS.**  
活動の記憶を、推論エンジンの外側の記録として持つ、という方向は仮説の参考になる。初期実験は LLM を使わない。後段でも、モデル状態の互換を仮定しない。

---

## 4. 原理・既存制約・GAS 仮説の対照

| 観点 | 既存設計が置いている単位 | 既存設計の制約 | GAS 仮説 |
| --- | --- | --- | --- |
| 実行の単位 | プロセス、スレッド、アクター、VM、ワークフロー実行 | 単位ごとに寿命と名前空間が違う | 活動の単位は AIdentity。実行容器は差し替え可能かもしれない |
| 分岐 | `fork`、チェックポイントの複数復元 | 分岐後は独立。統合はアプリ任せ | 分岐識別子と統合規則が要る |
| 保存 | レジスタ、ページ、装置、イベント履歴、外部テキスト | 保存形式が環境に依存する | 異種連続性には宣言的状態と権限が中心、という仮説 |
| 収束 | CRDT の join、合意の全順序 | 収束は型の意味に限る。合意は分割に弱い | 経験の統合は型設計の問題として残る |
| 権限 | UID、ケーパビリティ、リース | ホストやセッションに結び付きやすい | 権限は活動に付き、推論から独立する |
| 観測 | ホーム機械上の PID、サービスの単一出力 | 透明性は同質環境で設計されている | 端末切替で作業が複製されないこと |
| 記憶 | アドレス空間、ファイル、ワークフロー履歴、LLM 外部ストア | エンジン内部状態は可搬とは限らない | 記憶をエンジン外側の記録として扱えるか |

---

## 5. GAS-001 が答えられることと、答えられないこと

GAS-001 は、決定的な小さな C++ プログラムで、外部通信も LLM も使わず、アプリケーション状態の保存と再構成を測る。成功条件は実行前に置く。

### 5.1 答えられること

- 定義した処理点で、宣言的状態を保存できるか。
- その保存状態を二つのプロセス A / B として再開できるか。
- 同じ入力なら、中断なしの対照実行と結果が一致するか。
- 異なる入力なら、期待した分岐結果になり、互いの状態を壊さないか。
- 異なる入力で取ったチェックポイント、および破損した保存データを拒否できるか。
- 保存・拒否・再開のログ、再現手順、失敗例、計測を残せるか。

これらは、プロセス全体のライブ移行が動くことの証明ではない。チェックポイント拒否と分岐後の非干渉は、AIdentity の条件のうち「保存物の真正性」と「分岐の隔離」だけに触れる。

### 5.2 答えられないこと

- AIdentity の最終定義が正しいか。
- 分岐後の経験を、どう共有し、どう統合するか。
- 推論・学習・長期記憶を、プロセスと切り離して持てるか。
- 異なる CPU、OS、推論モデル、装置のあいだで、何を継承すれば活動が続くか。
- 複数活動が一つの AIdentity として機能する条件の全体。
- 二つの操作端末から一つの作業を観測し、切替で作業が複製されないこと（憲章上、GAS-001 の次段階）。
- CRIU、ライブマイグレーション、コンテナ移行が、GAS の目的に足りるか。
- 意識、人格、モデル状態の互換、任意ライブ移行。

### 5.3 GAS-001 の次に残る問い

1. 保存すべき最小の宣言的状態は何か。メモリ全体か、進行点と変数か。
2. チェックポイントの真正性は、入力の同一性と破損検出だけで足りるか。系譜識別子が要るか。
3. 分岐後の A と B が、共有ファイルへ書いたとき、何が壊れるか。隔離の境界はどこか。
4. スナップショット再構成と、入力ログの再生は、同じ対照結果を出すか。費用と失敗モードはどう違うか。
5. 観測の共有（次段階）で、「一つの作業」をプロセス一つと同一視してよいか。

---

## 6. 既存機構を GAS が再利用するときの実務上の含意

- 初期実験は、既存 Linux と通常のファイル I/O で足りる。カスタム OS や大きなハーネスは、小さな実験が要求するまで作らない。
- プロセスチェックポイントや VM 移行は、同一環境の道具としては使える。異種連続性の証明には使えない。
- 分岐の実験では、`fork` の共有資源（同じオープンファイル記述）を、アプリケーション状態の独立と混同しない。
- 統合の実験を始めるなら、先に「共有してよい記録」と「排他が必要な副作用」を分ける。CRDT とリースは、そのあとで候補になる。
- 権限と停止は、推論の外側に置く。ケーパビリティやリースは、そのための既存語彙である。
- LLM 記憶の論文は、外部記録の構成として読む。エンジン内部状態の可搬性の根拠にはしない。

---

## 7. 出典（本文で使った一次資料）

詳細な機械可読一覧は `docs/existing-systems-sources.md`。

- IEEE and The Open Group. *POSIX.1-2017 / The Open Group Base Specifications Issue 7, 2018 edition*. 2018. https://pubs.opengroup.org/onlinepubs/9699919799/
- IEEE and The Open Group. `fork()`. POSIX.1-2017. https://pubs.opengroup.org/onlinepubs/9699919799/functions/fork.html
- Michael Kerrisk and the Linux man-pages project. `fork(2)`. man-pages 6.20, 2026-06-05. https://man7.org/linux/man-pages/man2/fork.2.html
- Intel Corporation. *Intel 64 and IA-32 Architectures Software Developer's Manual, Volume 3A*. Chapter 3. https://www.intel.com/content/www/us/en/developer/articles/technical/intel-sdm.html
- Dennis M. Ritchie and Ken Thompson. The UNIX Time-Sharing System. *CACM* 17(7), 1974. DOI 10.1145/361011.361061
- CRIU project. Main Page; Checkpoint/Restore; What cannot be checkpointed; What can change after C/R; Advanced usage. https://criu.org/
- Paul H. Hargrove and Jason C. Duell. Berkeley Lab Checkpoint/Restart (BLCR) for Linux Clusters. *Journal of Physics: Conference Series* 46, 2006. DOI 10.1088/1742-6596/46/1/067
- E. N. Elnozahy, Lorenzo Alvisi, Yi-Min Wang, and David B. Johnson. A Survey of Rollback-Recovery Protocols in Message-Passing Systems. *ACM Computing Surveys* 34(3), 2002. DOI 10.1145/568522.568525
- Robert O'Callahan, Chris Jones, Nathan Froyd, Kyle Huey, Albert Noll, and Nimrod Partush. Engineering Record And Replay For Deployability. USENIX ATC, 2017. https://www.usenix.org/conference/atc17/technical-sessions/presentation/ocallahan
- Carl Hewitt, Peter Bishop, and Richard Steiger. A Universal Modular ACTOR Formalism for Artificial Intelligence. IJCAI, 1973. https://www.ijcai.org/Proceedings/73/Papers/027B.pdf
- Gul Agha. *Actors: A Model of Concurrent Computation in Distributed Systems*. MIT Press, 1986. DOI 10.7551/mitpress/1086.001.0001
- Marc Shapiro, Nuno Preguiça, Carlos Baquero, and Marek Zawirski. Conflict-free Replicated Data Types. INRIA RR-7687, 2011. https://inria.hal.science/inria-00609399
- Leslie Lamport. Time, Clocks, and the Ordering of Events in a Distributed System. *CACM* 21(7), 1978. DOI 10.1145/359545.359563
- Leslie Lamport. Paxos Made Simple. *ACM SIGACT News* 32(4), 2001. https://lamport.azurewebsites.net/pubs/paxos-simple.pdf
- Diego Ongaro and John Ousterhout. In Search of an Understandable Consensus Algorithm. USENIX ATC, 2014. https://www.usenix.org/conference/atc14/technical-sessions/presentation/ongaro
- Fred B. Schneider. Implementing Fault-Tolerant Services Using the State Machine Approach: A Tutorial. *ACM Computing Surveys* 22(4), 1990. DOI 10.1145/98163.98167
- Michael J. Fischer, Nancy A. Lynch, and Michael S. Paterson. Impossibility of Distributed Consensus with One Faulty Process. *JACM* 32(2), 1985. DOI 10.1145/3149.214121
- Cary G. Gray and David R. Cheriton. Leases. SOSP, 1989. DOI 10.1145/74851.74870
- Mike Burrows. The Chubby Lock Service for Loosely-Coupled Distributed Systems. OSDI, 2006. https://www.usenix.org/legacy/event/osdi06/tech/full_papers/burrows/burrows.pdf
- Fred Douglis and John Ousterhout. Transparent Process Migration: Design Alternatives and the Sprite Implementation. *Software: Practice and Experience* 21(8), 1991. DOI 10.1002/spe.4380210802
- Marvin M. Theimer, Keith A. Lantz, and David R. Cheriton. Preemptable Remote Execution Facilities for the V-System. SOSP, 1985. DOI 10.1145/323627.323629
- Amnon Barak and Richard Wheeler. MOSIX: An Integrated Multiprocessor UNIX. USENIX Winter Conference, 1989.
- Amnon Barak, Shai Guday, and Richard G. Wheeler. *The MOSIX Distributed Operating System*. Springer LNCS 672, 1993. DOI 10.1007/3-540-56663-5
- Jack B. Dennis and Earl C. Van Horn. Programming Semantics for Multiprogrammed Computations. *CACM* 9(3), 1966. DOI 10.1145/365230.365252
- Jerome H. Saltzer and Michael D. Schroeder. The Protection of Information in Computer Systems. *Proceedings of the IEEE* 63(9), 1975. https://web.mit.edu/saltzer/www/publications/protection/
- Mark S. Miller, Ka-Ping Yee, and Jonathan Shapiro. Capability Myths Demolished. SRL2003-02, 2003. https://srl.cs.jhu.edu/pubs/SRL2003-02.pdf
- Gerald J. Popek and Robert P. Goldberg. Formal Requirements for Virtualizable Third Generation Architectures. *CACM* 17(7), 1974. DOI 10.1145/361011.361073
- Christopher Clark et al. Live Migration of Virtual Machines. NSDI, 2005. https://www.usenix.org/conference/nsdi-05/live-migration-virtual-machines
- QEMU Project. Migration framework; Backwards compatibility; QEMU/KVM CPU model configuration. https://www.qemu.org/docs/master/devel/migration/
- Open Container Initiative. Runtime Specification. https://github.com/opencontainers/runtime-spec/blob/main/runtime.md
- opencontainers/runc. runc-checkpoint(8); runc-restore(8). https://github.com/opencontainers/runc
- Temporal Technologies. What is Durable Execution?; Workflows; Events and Event History. https://docs.temporal.io/durable-execution
- Charles Packer et al. MemGPT: Towards LLMs as Operating Systems. arXiv:2310.08560, 2023. https://arxiv.org/abs/2310.08560
- Joon Sung Park et al. Generative Agents: Interactive Simulacra of Human Behavior. UIST, 2023. arXiv:2304.03442. https://arxiv.org/abs/2304.03442

Elnozahy らの論文はサーベイである。チェックポイントの分類と一貫性条件の一次整理として使い、個別実装の挙動は CRIU、BLCR、POSIX の文書で確認した。
