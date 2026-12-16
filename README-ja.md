# SQLite3 用統計関数ライブラリ

SQLite3 に **258 個の統計関数** を追加するロード可能な拡張機能です。

[![CI](https://github.com/mitsuruk/sqlite3-stats/actions/workflows/ci.yml/badge.svg)](https://github.com/mitsuruk/sqlite3-stats/actions/workflows/ci.yml)
[![Docs](https://img.shields.io/badge/docs-online-brightgreen.svg)](https://mitsuruk.github.io/sqlite3-stats/)
[![License](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
[![C++17](https://img.shields.io/badge/C%2B%2B-17-blue.svg)](https://isocpp.org/)
[![Platform](https://img.shields.io/badge/platform-macOS%20%7C%20Linux%20%7C%20Windows-lightgrey.svg)](https://github.com/mitsuruk/sqlite3-stats/actions/workflows/ci.yml)
[![Tests](https://img.shields.io/badge/tests-266-brightgreen.svg)](https://github.com/mitsuruk/sqlite3-stats/actions/workflows/ci.yml)
[![Google Test](https://img.shields.io/badge/Google%20Test-472%20passed-brightgreen.svg)](https://github.com/google/googletest)

[English](README.md)

## 概要

sqlite3-stats (旧称: sqlite3StatisticalLibrary) は、SQL から直接呼び出せる 258 個の統計関数を提供する SQLite3 のロード可能な拡張機能です。[statcpp](https://github.com/mitsuruk/statcpp)（390 個の関数を持つ C++17 ヘッダーオンリー統計ライブラリ）をベースに構築されており、統計機能の厳選されたサブセットをネイティブ SQL 関数として公開しています。

全 258 関数は 266 件の結合テストおよび 472 件の Google Test 自動テストで検証済みです。

### 主な特徴

- **258 個の SQL 関数** — 記述統計、仮説検定、分布、リサンプリングなどをカバー
- **ランタイム依存なし** — 単一の共有ライブラリ（`.dylib` / `.so` / `.dll`）のみ
- **標準 SQL インターフェース** — `SELECT`、`GROUP BY`、`HAVING`、サブクエリなどで使用可能
- **ウィンドウ関数対応** — 移動統計量、移動平均、外れ値検出
- **JSON 出力** — 複合的な結果（複数値、度数表、検定結果）を JSON で返却
- **クロスプラットフォーム** — macOS, Linux, Windows (MSVC) 対応

### 関数カテゴリ

| カテゴリ | 個数 | 説明 |
| --- | --- | --- |
| 基本集約関数 | 24 | 単一カラム: `SELECT stat_xxx(col) FROM t` |
| パラメータ付き集約関数 | 20 | パラメータ指定: `SELECT stat_xxx(col, param) FROM t` |
| 2 カラム集約関数 | 27 | 2 カラム入力: `SELECT stat_xxx(col1, col2) FROM t` |
| ウィンドウ関数 | 26 | 全行スキャン型ウィンドウ関数（行ごとに値を返却） |
| 複合集約関数 | 41 | JSON 返却の集約関数、2 標本検定、生存時間解析 |
| スカラー関数 — 検定・補助 | 38 | 分布関数、比率検定、多重検定補正 |
| スカラー関数 — 分布・変換 | 83 | 連続・離散分布、効果量変換、検出力分析 |

`stat_bonferroni` はウィンドウ関数形式とスカラー形式の両方を持つため、個数の合計は 258 個の名前に対して 259 件になる。

## クイックスタート

### 前提条件

- CMake 3.20 以上
- C++17 コンパイラ: Apple Clang 17 以上, GCC 13 以上, または MSVC (Visual Studio 2022 以上)
- SQLite3 (CMake が自動ダウンロード)
- [statcpp](https://github.com/mitsuruk/statcpp) (CMake が自動ダウンロード)

### ビルド

#### macOS / Linux

```bash
git clone https://github.com/mitsuruk/sqlite3-stats.git
cd sqlite3-stats
cmake -B build
cmake --build build
```

#### Windows (MSVC)

```powershell
git clone https://github.com/mitsuruk/sqlite3-stats.git
cd sqlite3-stats
cmake -B build
cmake --build build --config Release
```

以下が生成されます:

- `ext_funcs.dylib` (macOS) / `ext_funcs.so` (Linux) / `ext_funcs.dll` (Windows) — ロード可能な拡張機能
- `a.out` / `a.out.exe` — テストランナー (266 テスト)

### テストの実行

#### macOS / Linux

```bash
./build/a.out
# [OK] All tests completed (266 tests).
```

#### Windows (MSVC)

```powershell
.\build\Release\a.out.exe
# [OK] All tests completed (266 tests).
```

#### Google Test スイート (macOS / Linux のみ)

[Google Test](https://github.com/google/googletest) が必要です (macOS: `brew install googletest`).

> **注意**: Windows (MSVC) では動的リンクの DLL 境界問題により Google Test は非対応です.

```bash
cmake -B build -DSTAT_TESTS=true
cmake --build build

# CTest 経由で実行
ctest --test-dir build --output-on-failure

# Google Test 実行ファイルを直接実行
./build/stat_tests

# 特定のテストスイートのみ実行
./build/stat_tests --gtest_filter="BasicAggregates.*"
```

| テストファイル | 関数数 | テスト数 |
|---|---|---|
| basic_aggregates_test.cpp | 24 | 63 |
| parameterized_aggregates_test.cpp | 20 | 56 |
| two_column_aggregates_test.cpp | 27 | 66 |
| window_functions_test.cpp | 26 | 56 |
| complex_aggregates_test.cpp | 41 | 83 |
| scalar_tests_helpers_test.cpp | 38 | 46 |
| scalar_distributions_test.cpp | 83 | 102 |
| **合計** | **258** | **472** |

`stat_bonferroni` はウィンドウ関数形式とスカラー形式の両方を持つため両カテゴリ
に計上しており、関数数の列は 258 個の名前に対して 259 件になる。

### 拡張機能のロード

#### sqlite3 CLI から

```sql
-- .load コマンド（推奨）
.load ./ext_funcs sqlite3_ext_funcs_init

-- または load_extension() を使用
SELECT load_extension('./ext_funcs', 'sqlite3_ext_funcs_init');
```

#### C/C++ から

```cpp
sqlite3_enable_load_extension(db, 1);
// macOS
sqlite3_load_extension(db, "./ext_funcs.dylib", "sqlite3_ext_funcs_init", &errmsg);
// Linux
sqlite3_load_extension(db, "./ext_funcs.so",    "sqlite3_ext_funcs_init", &errmsg);
// Windows
sqlite3_load_extension(db, "./ext_funcs.dll",   "sqlite3_ext_funcs_init", &errmsg);
```

> **注意**: エントリポイント `sqlite3_ext_funcs_init` を明示的に指定する必要があります。SQLite の自動検出はアンダースコアを除去するため、自動では見つかりません。

## 使用例

### 記述統計

```sql
SELECT stat_mean(score), stat_stdev(score), stat_median(score)
FROM exam_results;

SELECT class, stat_mean(score), stat_cv(score)
FROM exam_results
GROUP BY class;
```

### 仮説検定

```sql
-- 1 標本 t 検定（H0: mu = 50）
SELECT stat_t_test(score, 50) FROM exam_results;

-- 2 標本 Welch の t 検定: 2 つの値の列を比較する（JSON を返却）
SELECT stat_t_test_welch(control, treatment) FROM trial;
```

### ウィンドウ関数

```sql
-- フレームはパーティション全体を範囲にする必要がある。
-- stat_ema の第 2 引数はスパンで、alpha = 2 / (span + 1)。
SELECT date, price,
       stat_rolling_mean(price, 7) OVER w AS ma7,
       stat_ema(price, 7)          OVER w AS ema7
FROM stock_prices
WINDOW w AS (ORDER BY date ROWS BETWEEN UNBOUNDED PRECEDING AND UNBOUNDED FOLLOWING)
ORDER BY date;
```

### 分布関数（スカラー）

```sql
-- 正規分布の分位点（95% の z 値）
SELECT stat_normal_quantile(0.975, 0, 1);  -- 1.96

-- 検出力分析: 2 標本 t 検定に必要なサンプルサイズ
-- 引数は 効果量, 検出力, alpha の順。1 群あたりの n を返す（正規近似）。
SELECT stat_n_t2(0.5, 0.80, 0.05);  -- 63
```

## 共通仕様

- **NULL の扱い**: すべての集約関数・ウィンドウ関数で NULL 値は暗黙的に無視されます。
- **データ不足時**: 非 NULL 値が十分でない場合は `NULL` を返します（例: 分散の計算には n >= 2 が必要）。
- **数値精度**: IEEE 754 倍精度（64 ビット）。`NaN` および `Inf` は `NULL` にマッピングされます。
- **JSON 出力**: 複合集約関数の結果は JSON 文字列（オブジェクトまたは配列）として返されます。

## 関数リファレンス

全 258 関数の詳細ドキュメント:

- [関数リファレンス（ハブ）](doc/function_reference-ja.md)
  - [NULL・NaN・Inf の注意事項](doc/nan_notes-ja.md)
  - [基本集約関数（24）](doc/ref/basic_aggregates-ja.md)
  - [パラメータ付き集約関数（20）](doc/ref/parameterized_aggregates-ja.md)
  - [2 カラム集約関数（27）](doc/ref/two_column_aggregates-ja.md)
  - [ウィンドウ関数（26）](doc/ref/window_functions-ja.md)
  - [複合集約関数（41）](doc/ref/complex_aggregates-ja.md)
  - [スカラー関数 — 検定・補助（38）](doc/ref/scalar_tests_helpers-ja.md)
  - [スカラー関数 — 分布・変換（83）](doc/ref/scalar_distributions-ja.md)

## プロジェクト構成

```text
sqlite3-stats/
├── CMakeLists.txt
├── README.md                              # 英語版 README
├── README-ja.md                           # このファイル（日本語版）
├── tests/
│   ├── test_helpers.hpp                   # Google Test フィクスチャ・ヘルパー
│   ├── basic_aggregates_test.cpp          # 24 関数, 63 テスト
│   ├── parameterized_aggregates_test.cpp  # 20 関数, 56 テスト
│   ├── two_column_aggregates_test.cpp     # 27 関数, 66 テスト
│   ├── window_functions_test.cpp          # 26 関数, 56 テスト
│   ├── complex_aggregates_test.cpp        # 41 関数, 83 テスト
│   ├── scalar_tests_helpers_test.cpp      # 38 関数, 46 テスト
│   └── scalar_distributions_test.cpp      # 83 関数, 102 テスト
├── src/
│   ├── ext_funcs.cpp                      # 拡張機能: 258 個の SQL 関数
│   ├── main.cpp                           # レガシーテストランナー（266 テスト）
│   └── include/                           # ローカルヘッダー
├── doc/
│   ├── function_reference.md              # 関数リファレンス（英語版）
│   ├── function_reference-ja.md           # 関数リファレンス（日本語版）
│   ├── nan_notes.md                       # NULL・NaN・Inf の注意事項（英語版）
│   ├── nan_notes-ja.md                    # NULL・NaN・Inf の注意事項（日本語版）
│   ├── sqlite3lib_LOAD_EXTENSION.md       # 拡張機能の実装ガイド（英語版）
│   ├── sqlite3lib_LOAD_EXTENSION-ja.md    # 拡張機能の実装ガイド（日本語版）
│   └── ref/                               # カテゴリ別の関数詳細
│       ├── basic_aggregates.md            # 英語版
│       ├── basic_aggregates-ja.md         # 日本語版
│       ├── parameterized_aggregates.md
│       ├── parameterized_aggregates-ja.md
│       ├── two_column_aggregates.md
│       ├── two_column_aggregates-ja.md
│       ├── window_functions.md
│       ├── window_functions-ja.md
│       ├── complex_aggregates.md
│       ├── complex_aggregates-ja.md
│       ├── scalar_tests_helpers.md
│       ├── scalar_tests_helpers-ja.md
│       ├── scalar_distributions.md
│       └── scalar_distributions-ja.md
├── cmake/
│   ├── sqlite3.cmake                      # SQLite3 自動ダウンロード
│   └── statcpp.cmake                      # statcpp 自動ダウンロード
└── download/                              # 自動ダウンロードされた依存関係
    ├── sqlite3/
    └── statcpp/
```

## 関連プロジェクト

sqlite3-stats は **statcpp ファミリー** の一部です。用途に応じて選択してください:

| 用途 | リポジトリ | 説明 |
| --- | --- | --- |
| C++ ライブラリ | [statcpp](https://github.com/mitsuruk/statcpp) | C++17 ヘッダーオンリー統計ライブラリ (390 関数) |
| UNIX CLI | [statcppCLI](https://github.com/mitsuruk/statcppCLI) | UNIX パイプライン向けコマンドラインツール |
| SQL (SQLite3) | **sqlite3-stats** (このリポジトリ) | SQLite3 ロード可能な拡張機能 (258 関数) |

**対応 statcpp バージョン**: v0.8.1 以降

## 動作確認環境

- macOS + Apple clang version 21.0.0 (clang-2100.4.1.1)
- Ubuntu 24.04 g++-13 (Ubuntu 13.3.0-6ubuntu2~24.04.1) 13.3.0
- Windows 11 (ARM64, Parallels) + MSVC 19.x (Visual Studio 2026 Community)
- CI (GitHub Actions): `macos-latest` と `ubuntu-24.04` で `a.out` と
  Google Test を, `windows-latest` で `a.out` を実行する

**必要な SQLite のバージョン**: 3.25.0 以上. 本拡張が使うウィンドウ関数の API
(`sqlite3_create_window_function`) が追加されたバージョンである.
拡張とウィンドウ関数の例は 3.25.0 と 3.28.0 でも実行して確認した.
JSON の結果を読むドキュメントの例は `json_extract()` を使う. これは SQLite 3.38.0 以降に組み込まれており,
それより前のバージョンでは `-DSQLITE_ENABLE_JSON1` を付けたビルドが必要である.

macOS で確認した SQLite のバージョン (2026-12-11):

- **SQLite 3.55.0**: ビルドがダウンロードしたバージョン. Google Test スイートと `a.out` にリンクして確認.
- **sqlite3 CLI 3.50.2**: `.load` で拡張をロードし, ドキュメントの例を実行して確認.

`cmake/sqlite3.cmake` は `download/sqlite3/` にキャッシュがなければ最新の SQLite をダウンロードするため,
新規ビルドや CI ではより新しいバージョンが使われることがある.

## ライセンス

このプロジェクトは MIT ライセンスの下で公開されています。

### 依存ライブラリ

| ライブラリ | ライセンス |
| --- | --- |
| [statcpp](https://github.com/mitsuruk/statcpp) | MIT License |
| [SQLite3](https://www.sqlite.org/) | Public Domain |

## 謝辞

このプロジェクトの開発には以下のツールを活用しています:

- **[statcpp](https://github.com/mitsuruk/statcpp)** — C++17 ヘッダーオンリー統計ライブラリ（390 関数）

英語を母語としないため, 次の用途で AI ツールを使いました.

- **Claude Code for VS Code Opus 5.5 Medium**
- **OpenAI ChatGPT 6.2 Sol**

用途:

- 長い英文 (ドキュメントやコメント) の添削と, 日本語版から英語版への訳し漏れのチェック
- 適切な関数名, 変数名の候補の提案
- Google Test のテストコードのテンプレート作成. エッジケースなどのテストは手で追加しています
- API仕様変更に伴うサンプルコードのリファクタリング項目のリストアップ

---

**免責事項**: このライブラリは数値安定性や極端なエッジケースへの対応において、商用の統計ソフトウェアと同等のレベルを保証するものではありません。研究や本番環境で結果を使用する場合は、R や Python/SciPy などの確立されたツールとのクロスバリデーションを推奨します。
