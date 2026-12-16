# Statistical Functions for SQLite3

A loadable extension that adds **258 statistical functions** to SQLite3.

[![CI](https://github.com/mitsuruk/sqlite3-stats/actions/workflows/ci.yml/badge.svg)](https://github.com/mitsuruk/sqlite3-stats/actions/workflows/ci.yml)
[![Docs](https://img.shields.io/badge/docs-online-brightgreen.svg)](https://mitsuruk.github.io/sqlite3-stats/)
[![License](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
[![C++17](https://img.shields.io/badge/C%2B%2B-17-blue.svg)](https://isocpp.org/)
[![Platform](https://img.shields.io/badge/platform-macOS%20%7C%20Linux%20%7C%20Windows-lightgrey.svg)](https://github.com/mitsuruk/sqlite3-stats/actions/workflows/ci.yml)
[![Tests](https://img.shields.io/badge/tests-266-brightgreen.svg)](https://github.com/mitsuruk/sqlite3-stats/actions/workflows/ci.yml)
[![Google Test](https://img.shields.io/badge/Google%20Test-472%20passed-brightgreen.svg)](https://github.com/google/googletest)

[日本語](README-ja.md)

## Overview

sqlite3-stats (formerly sqlite3StatisticalLibrary) is a SQLite3 loadable extension that provides 258 statistical functions callable directly from SQL. Built on [statcpp](https://github.com/mitsuruk/statcpp) (a C++17 header-only statistics library with 390 functions), this extension exposes a curated subset of statistical capabilities as native SQL functions.

All 258 functions are verified by 266 integration tests and 472 Google Test automated tests.

### Key Features

- **258 SQL functions** covering descriptive statistics, hypothesis testing, distributions, resampling, and more
- **Zero dependencies at runtime** — a single shared library (`.dylib` / `.so` / `.dll`)
- **Standard SQL interface** — use with `SELECT`, `GROUP BY`, `HAVING`, subqueries, etc.
- **Window function support** — rolling statistics, moving averages, outlier detection
- **JSON output** — complex results (multi-value, frequency tables, test results) returned as JSON
- **Cross-platform** — macOS, Linux, and Windows (MSVC)

### Function Categories

| Category | Count | Description |
| --- | --- | --- |
| Basic aggregates | 24 | Single-column: `SELECT stat_xxx(col) FROM t` |
| Parameterized aggregates | 20 | With parameters: `SELECT stat_xxx(col, param) FROM t` |
| Two-column aggregates | 27 | Two-column input: `SELECT stat_xxx(col1, col2) FROM t` |
| Window functions | 26 | Full-scan window functions returning one value per row |
| Complex aggregates | 41 | JSON-returning aggregates, two-sample tests, survival analysis |
| Scalar — tests/helpers | 38 | Distribution functions, proportion tests, multiple testing corrections |
| Scalar — distributions | 83 | Continuous/discrete distributions, effect size conversions, power analysis |

`stat_bonferroni` has both a window form and a scalar form, so the counts add up
to 259 for 258 distinct names.

## Quick Start

### Prerequisites

- CMake 3.20+
- C++17 compiler: Apple Clang 17+, GCC 13+, or MSVC (Visual Studio 2022+)
- SQLite3 (downloaded automatically by CMake)
- [statcpp](https://github.com/mitsuruk/statcpp) (downloaded automatically by CMake)

### Build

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

This produces:

- `ext_funcs.dylib` (macOS) / `ext_funcs.so` (Linux) / `ext_funcs.dll` (Windows) — the loadable extension
- `a.out` / `a.out.exe` — test runner (266 tests)

### Run Tests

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

#### Google Test Suite (macOS / Linux only)

Requires [Google Test](https://github.com/google/googletest) (`brew install googletest` on macOS).

> **Note**: Google Test is not supported on Windows (MSVC) due to DLL boundary issues with dynamic linking.

```bash
cmake -B build -DSTAT_TESTS=true
cmake --build build

# Run via CTest
ctest --test-dir build --output-on-failure

# Run the Google Test executable directly
./build/stat_tests

# Run a specific test suite
./build/stat_tests --gtest_filter="BasicAggregates.*"
```

| Test file | Functions | Tests |
|---|---|---|
| basic_aggregates_test.cpp | 24 | 63 |
| parameterized_aggregates_test.cpp | 20 | 56 |
| two_column_aggregates_test.cpp | 27 | 66 |
| window_functions_test.cpp | 26 | 56 |
| complex_aggregates_test.cpp | 41 | 83 |
| scalar_tests_helpers_test.cpp | 38 | 46 |
| scalar_distributions_test.cpp | 83 | 102 |
| **Total** | **258** | **472** |

`stat_bonferroni` is counted under both window functions and scalar test
helpers, since it has a form of each, so the function column lists 259 entries
for 258 distinct names.

### Load the Extension

#### From the sqlite3 CLI

```sql
-- .load command (recommended)
.load ./ext_funcs sqlite3_ext_funcs_init

-- Or via load_extension()
SELECT load_extension('./ext_funcs', 'sqlite3_ext_funcs_init');
```

#### From C/C++

```cpp
sqlite3_enable_load_extension(db, 1);
// macOS
sqlite3_load_extension(db, "./ext_funcs.dylib", "sqlite3_ext_funcs_init", &errmsg);
// Linux
sqlite3_load_extension(db, "./ext_funcs.so",    "sqlite3_ext_funcs_init", &errmsg);
// Windows
sqlite3_load_extension(db, "./ext_funcs.dll",   "sqlite3_ext_funcs_init", &errmsg);
```

> **Note**: The entry point `sqlite3_ext_funcs_init` must be specified explicitly. SQLite's auto-detection strips underscores and will not find it automatically.

## Usage Examples

### Descriptive Statistics

```sql
SELECT stat_mean(score), stat_stdev(score), stat_median(score)
FROM exam_results;

SELECT class, stat_mean(score), stat_cv(score)
FROM exam_results
GROUP BY class;
```

### Hypothesis Testing

```sql
-- One-sample t-test (H0: mu = 50)
SELECT stat_t_test(score, 50) FROM exam_results;

-- Two-sample Welch's t-test on two value columns (returns JSON)
SELECT stat_t_test_welch(control, treatment) FROM trial;
```

### Window Functions

```sql
-- The frame must cover the whole partition.
-- stat_ema takes a span: alpha = 2 / (span + 1).
SELECT date, price,
       stat_rolling_mean(price, 7) OVER w AS ma7,
       stat_ema(price, 7)          OVER w AS ema7
FROM stock_prices
WINDOW w AS (ORDER BY date ROWS BETWEEN UNBOUNDED PRECEDING AND UNBOUNDED FOLLOWING)
ORDER BY date;
```

### Distribution Functions (Scalar)

```sql
-- Normal distribution quantile (z-value for 95%)
SELECT stat_normal_quantile(0.975, 0, 1);  -- 1.96

-- Power analysis: required sample size for two-sample t-test
-- Arguments: effect size, power, alpha. Returns n per group (normal approximation).
SELECT stat_n_t2(0.5, 0.80, 0.05);  -- 63
```

## Common Specifications

- **NULL handling**: NULL values are silently ignored in all aggregate/window functions.
- **Insufficient data**: Returns `NULL` when there are not enough non-NULL values (e.g., variance requires n >= 2).
- **Numeric precision**: IEEE 754 double precision (64-bit). `NaN` and `Inf` are mapped to `NULL`.
- **JSON output**: Complex aggregates return results as JSON strings (objects or arrays).

## Function Reference

Full documentation for all 258 functions:

- [Function Reference (hub)](doc/function_reference.md)
  - [NULL, NaN and Inf Notes](doc/nan_notes.md)
  - [Basic Aggregates (24)](doc/ref/basic_aggregates.md)
  - [Parameterized Aggregates (20)](doc/ref/parameterized_aggregates.md)
  - [Two-Column Aggregates (27)](doc/ref/two_column_aggregates.md)
  - [Window Functions (26)](doc/ref/window_functions.md)
  - [Complex Aggregates (41)](doc/ref/complex_aggregates.md)
  - [Scalar — Tests/Helpers (38)](doc/ref/scalar_tests_helpers.md)
  - [Scalar — Distributions/Transforms (83)](doc/ref/scalar_distributions.md)

## Project Structure

```text
sqlite3-stats/
├── CMakeLists.txt
├── README.md                              # This file (English)
├── README-ja.md                           # Japanese README
├── tests/
│   ├── test_helpers.hpp                   # Google Test fixture & helpers
│   ├── basic_aggregates_test.cpp          # 24 functions, 63 tests
│   ├── parameterized_aggregates_test.cpp  # 20 functions, 56 tests
│   ├── two_column_aggregates_test.cpp     # 27 functions, 66 tests
│   ├── window_functions_test.cpp          # 26 functions, 56 tests
│   ├── complex_aggregates_test.cpp        # 41 functions, 83 tests
│   ├── scalar_tests_helpers_test.cpp      # 38 functions, 46 tests
│   └── scalar_distributions_test.cpp      # 83 functions, 102 tests
├── src/
│   ├── ext_funcs.cpp                      # Extension: 258 SQL functions
│   ├── main.cpp                           # Legacy test runner (266 tests)
│   └── include/                           # Local headers
├── doc/
│   ├── function_reference.md              # Function reference hub (English)
│   ├── function_reference-ja.md           # Function reference hub (Japanese)
│   ├── nan_notes.md                       # NULL, NaN and Inf notes (English)
│   ├── nan_notes-ja.md                    # NULL, NaN and Inf notes (Japanese)
│   ├── sqlite3lib_LOAD_EXTENSION.md       # Extension implementation guide (English)
│   ├── sqlite3lib_LOAD_EXTENSION-ja.md    # Extension implementation guide (Japanese)
│   └── ref/                               # Per-category function details
│       ├── basic_aggregates.md            # English
│       ├── basic_aggregates-ja.md         # Japanese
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
│   ├── sqlite3.cmake                      # SQLite3 auto-download
│   └── statcpp.cmake                      # statcpp auto-download
└── download/                              # Auto-downloaded dependencies
    ├── sqlite3/
    └── statcpp/
```

## Related Projects

sqlite3-stats is part of the **statcpp family**. Choose the one that fits your use case:

| Use case | Repository | Description |
| --- | --- | --- |
| C++ library | [statcpp](https://github.com/mitsuruk/statcpp) | C++17 header-only statistics library (390 functions) |
| UNIX CLI | [statcppCLI](https://github.com/mitsuruk/statcppCLI) | Command-line interface for UNIX pipelines |
| SQL (SQLite3) | **sqlite3-stats** (this repo) | SQLite3 loadable extension (258 functions) |

**Required statcpp version**: v0.8.1 or later

## Tested Environments

- macOS + Apple clang version 21.0.0 (clang-2100.4.1.1)
- Ubuntu 24.04 g++-13 (Ubuntu 13.3.0-6ubuntu2~24.04.1) 13.3.0
- Windows 11 (ARM64, Parallels) + MSVC 19.x (Visual Studio 2026 Community)
- CI (GitHub Actions): `macos-latest` and `ubuntu-24.04` run `a.out` and the
  Google Test suite; `windows-latest` runs `a.out`

**Required SQLite version**: 3.25.0 or later, which added the window function
API (`sqlite3_create_window_function`) that this extension uses. The extension
and the window function examples were run on 3.25.0 and 3.28.0 as well. The
documentation examples that read JSON results use `json_extract()`, which is
built into SQLite 3.38.0 and later; earlier versions need a build with
`-DSQLITE_ENABLE_JSON1`.

SQLite versions tested on macOS (2026-12-11):

- **SQLite 3.55.0**: the version the build downloaded, linked into the Google Test
  suite and `a.out`.
- **sqlite3 CLI 3.50.2**: loading the extension with `.load` and running the
  documentation examples.

`cmake/sqlite3.cmake` downloads the latest SQLite release when no cached copy is
in `download/sqlite3/`, so a fresh build or a CI run may use a newer version.

## License

This project is licensed under the MIT License.

### Dependencies

| Library | License |
| --- | --- |
| [statcpp](https://github.com/mitsuruk/statcpp) | MIT License |
| [SQLite3](https://www.sqlite.org/) | Public Domain |

## Acknowledgments

This project uses the following tools:

- **[statcpp](https://github.com/mitsuruk/statcpp)** — C++17 header-only statistics library (390 functions)

English is not my native language, so I used AI tools for the following
purposes.

- **Claude Code for VS Code Opus 5.5 Medium**
- **OpenAI ChatGPT 6.2 Sol**

Uses:

- Proofreading long English text (documentation and comments), and checking
  the English version for passages missed in translation from the Japanese
  version
- Suggesting candidate names for functions and variables
- Creating templates for the Google Test code. Tests for edge cases and
  similar cases were added by hand
- Listing the refactoring items for the sample code that followed API
  specification changes

---

**Disclaimer**: This library is not intended to replace commercial statistical software in terms of numerical stability or edge-case handling. When using results in research or production, we recommend cross-validating with established tools such as R or Python/SciPy.
