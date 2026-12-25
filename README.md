# Gas

# GAS-001

アプリケーション状態の保存、分岐、再開を測る最小実験。OS プロセスのライブマイグレーションでも、LLM の思考の移送でもない。

成功条件と失敗条件は、実験実行前に `docs/gas-001-spec.md` で固定している。

## 必要なもの

- Linux
- `g++`（C++17）
- `make`
- `python3`
- `sha256sum`

外部通信は使わない。

## ビルド

```
make
```

生成物は `build/gas001`。

## 再現

```
./scripts/reproduce.sh
```

このコマンドは、ビルド、対照実行、チェックポイント、二つの再開プロセス、入力不一致と破損の拒否、二つの操作端からの観測を順に実行する。生ログは `results/` に書く。いずれかの成功条件を満たさなければ、非ゼロで終了する。

## 手動実行の例

```
./build/gas001 control --prefix fixtures/prefix.txt --cont fixtures/cont-same.txt --out /tmp/control.txt
./build/gas001 checkpoint --prefix fixtures/prefix.txt --out /tmp/state.ckpt
./build/gas001 resume --checkpoint /tmp/state.ckpt --prefix fixtures/prefix.txt --cont fixtures/cont-same.txt --out /tmp/resume-a.txt
```

操作端の試験は `reproduce.sh` がタスクプロセスと二つの操作プロセスを起動する。

## 結果

実行後の記録は `docs/gas-001-results.md`。生ログは `results/`。条件を満たさない場合は、不合格として残す。最初の不合格実行は `results/failed-run-1/` に残している。

## 研究ノート

- `docs/project-context.md`
- `docs/existing-systems-comparison.md`
- `docs/existing-systems-sources.md`
