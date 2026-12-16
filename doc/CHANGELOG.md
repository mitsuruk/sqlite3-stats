# Changelog

This document records the change history of sqlite3StatisticalLibrary.

This project follows [Semantic Versioning](https://semver.org/).

## [Unreleased]

### Added

- **Nine group-column functions**, taking a value column and a group column in the same form as
  `stat_anova1`. Groups are numbered 0, 1, 2, … in ascending order of the group column's values.
  The SQL function count goes from 249 to 258.

  | Function | Description |
  |---|---|
  | `stat_kruskal_wallis(val, grp)` | Kruskal-Wallis test |
  | `stat_levene(val, grp)` | Levene test for homogeneity of variance |
  | `stat_bartlett(val, grp)` | Bartlett test for homogeneity of variance |
  | `stat_cohens_f(val, grp)` | Cohen's f, the one-way ANOVA effect size |
  | `stat_tukey_hsd(val, grp [,alpha])` | Tukey HSD post-hoc, all pairs |
  | `stat_bonferroni_posthoc(val, grp [,alpha])` | Bonferroni post-hoc, all pairs |
  | `stat_scheffe_posthoc(val, grp [,alpha])` | Scheffe post-hoc, all pairs |
  | `stat_dunnett_posthoc(val, grp [,ctrl, alpha])` | Dunnett post-hoc, against a control |
  | `stat_stratified_sample(val, grp [,ratio])` | Stratified random sample |

  `stat_levene` and `stat_bartlett` close a practical gap: the equal-variance assumption behind
  `stat_anova1` and `stat_t_test2` could not be checked from SQL at all. Levene uses the
  median-based Brown-Forsythe form, matching the default of R's `car::leveneTest()`; Bartlett
  matches R's `bartlett.test()`. `stat_kruskal_wallis` matches R's `kruskal.test()` and
  `stat_tukey_hsd` matches R's `TukeyHSD()`, though statcpp reports a comparison as
  group1 - group2 with group1 the lower index, so the mean difference and interval bounds are
  negated relative to R's "2-1" convention. `stat_dunnett_posthoc` uses a Bonferroni
  approximation rather than the exact multivariate t distribution.

  The post-hoc functions compute the one-way ANOVA internally, so they are called on the raw
  value and group columns. Optional parameters may be omitted from the right: `alpha` defaults
  to 0.05, Dunnett's control group index to 0, and the sampling ratio to 0.5.

  ```sql
  -- Check the assumption, then run the test, then locate the differences
  SELECT stat_levene(score, class_id)   AS levene,
         stat_anova1(score, class_id)   AS anova,
         stat_tukey_hsd(score, class_id) AS posthoc
  FROM exam_results;
  ```

  Implemented with the existing two-column aggregate templates plus one new
  `TwoColumnParamAggregateText` (two columns and parameters returning JSON), which mirrors the
  existing `TwoColumnParamAggregate`. The group-splitting code was extracted from `calc_anova1`
  into a shared `split_by_group()` helper.

### Changed

- **CI runs the Google Test suite** on `macos-latest` and `ubuntu-24.04`
  (`-DSTAT_TESTS=ON`, then `ctest`), after `a.out`. It ran only `a.out` before,
  so the GCC failures fixed by statcpp v0.8.1 went unnoticed. Windows (MSVC)
  still runs only `a.out`, since the suite is not built on MSVC.
- **CI pins the Ubuntu runner to `ubuntu-24.04`** instead of `ubuntu-latest`.
  `ubuntu-latest` moved to 26.04, whose Google Test package (1.17.0) is built
  by a newer GCC and does not link with the CI's g++-13 (undefined
  `__cxa_call_terminate`).
- **CI can be started by hand** (`workflow_dispatch`), from the Actions tab or
  with `gh workflow run CI`, as in DuckDB-stats.
- **A `NULL` argument or parameter now gives `NULL`, as in SQL**: SQLite reads
  `NULL` as 0 through `sqlite3_value_double()`, so `stat_normal_cdf(NULL)`
  returned 0.5, `stat_percentile(v, NULL)` the minimum and
  `stat_t_cdf(1.0, NULL)` an error. Now every scalar function returns `NULL`
  when any argument is `NULL` (like `abs(NULL)`), a parameterized aggregate
  returns `NULL` when a parameter is `NULL`, and a window function returns
  `NULL` on every row (like `lag(v, NULL)`). The optional `mu` and `sigma` of
  the normal-distribution functions also give `NULL` when `NULL`; they take
  their defaults only when left out. Omitting a parameter still selects its
  default. `NULL` rows in the data are handled as before.

### Fixed

- **Text labels were read as 0**: the group column of `stat_anova1`,
  `stat_kruskal_wallis`, `stat_levene`, `stat_bartlett`, `stat_cohens_f`,
  `stat_tukey_hsd`, `stat_bonferroni_posthoc`, `stat_scheffe_posthoc`,
  `stat_dunnett_posthoc` and `stat_stratified_sample`, and both columns of
  `stat_contingency_table` and `stat_chisq_independence`, were read as numbers,
  so every text label became 0. The group functions silently returned `NULL`,
  `stat_contingency_table` returned a 1x1 table and `stat_chisq_independence`
  raised an error. These columns now accept text (and blob) labels. Numeric
  labels give exactly the same results as before; with text, the labels sort in
  SQLite's order (numbers, then text, then blobs), which also sets the control
  index of `stat_dunnett_posthoc`. `stat_logrank` still takes a numeric group
  (0 versus any other value).
- **The rolling window functions placed each window on the wrong row**:
  `stat_rolling_mean`, `stat_rolling_std`, `stat_rolling_min`,
  `stat_rolling_max`, `stat_rolling_sum` and `stat_moving_avg` returned, on row
  i, the window that starts at row i, while the documentation promised the most
  recent n values. Row i now holds the window that ends at row i: the first
  n - 1 rows return `NULL`, and so does any window that contains a `NULL` row.
- **`stat_moving_avg` returned `NULL` for every row after a `NULL`**: it is now
  equivalent to `stat_rolling_mean`, as documented (this relies on statcpp
  0.5.0, see Dependencies).
- **`stat_lag` returned each row's own value**: the result of `statcpp::lag` was
  not shifted, so row i held x[i] and the last k rows were `NULL`. Row i now
  holds x[i - k] and the first k rows are `NULL`, matching SQL's `lag()`.
- **`stat_bh_correction` and `stat_holm_correction` returned incorrect adjusted p-values**: both
  reimplemented the correction formula locally instead of delegating to statcpp, and omitted the
  monotonicity step that both procedures require. BH takes a cumulative minimum over p-values in
  descending order and Holm a cumulative maximum in ascending order; the per-row formulas
  `min(p * total / rank, 1)` and `min(p * (total - rank + 1), 1)` cannot express either, because
  an adjusted value depends on the other p-values in the set. For `p = (0.040, 0.041, 0.042)`:

  ```text
  p        BH (was)   BH (now)   Holm (was)   Holm (now)
  0.040    0.120      0.042      0.120        0.120
  0.041    0.0615     0.042      0.082        0.120
  0.042    0.042      0.042      0.042        0.120
  ```

  R's `p.adjust()` gives 0.042 for all three under BH and 0.12 under Holm, matching the new
  column. The Holm error was anti-conservative: the largest p-value was adjusted to 0.042 rather
  than 0.12, turning a non-significant result into a false positive at α = 0.05.

  Both are now full-scan window functions taking a single argument, delegating to
  `statcpp::benjamini_hochberg_correction()` and `statcpp::holm_correction()`. The three-argument
  scalar forms have been **removed**; a caller no longer supplies `rank` and `total`:

  ```sql
  -- before (removed)
  SELECT stat_bh_correction(p, ROW_NUMBER() OVER (ORDER BY p), COUNT(*) OVER ()) FROM t;

  -- now
  SELECT stat_bh_correction(p) OVER (
      ORDER BY id ROWS BETWEEN UNBOUNDED PRECEDING AND UNBOUNDED FOLLOWING
  ) FROM t;
  ```

  NULL rows are excluded from the correction and stay NULL in the output. `stat_bonferroni(p, m)`
  was already correct and is unchanged; a one-argument window form `stat_bonferroni(p)` was added
  for consistency. The total SQL function count is unchanged at 249.

- **An exception from any callback terminated the host process**: `ext_funcs.cpp` contained no
  exception handling at all. statcpp reports an argument outside a function's domain by throwing
  `std::invalid_argument`, and SQLite invokes its callbacks across a C ABI, so the exception
  unwound C frames and reached `std::terminate`. A plain SQL expression was enough to kill any
  process that had loaded the extension:

  ```text
  sqlite> SELECT stat_poisson_quantile(1.5, 2.5);
  libc++abi: terminating due to uncaught exception of type std::invalid_argument
  ```

  Every callback body now runs through `invoke_guarded()`, which converts an exception into an
  ordinary SQL error via `sqlite3_result_error()`. The statement fails, the connection stays
  usable, and the process survives. The guard is applied at the registration boundary rather than
  at each call site: `register_scalar()` and `register_scalar_nd()` take the implementation as a
  non-type template parameter and always install a guarded stub, so an unguarded scalar function
  cannot be registered. The eight aggregate and window templates and `stat_logrank` wrap their
  `xStep`, `xValue` and `xFinal` bodies directly.
- **Aggregate state leaked when a computation threw**: each `xFinal` released its heap-allocated
  state by calling `cleanupState()` on the normal path, which an exception skipped. Release is now
  handled by the RAII guard `AggregateStateGuard`, so the state is destroyed on every path.
- **`stat_poisson_quantile()`, `stat_geometric_quantile()` and `stat_nbinom_quantile()` returned
  `-1` at q = 1.0**: these distributions have unbounded support, so no finite value satisfies
  q = 1.0. statcpp signals this with the largest representable unsigned value, which the wrapper
  cast straight to a signed integer. They now return `NULL`. The binomial, hypergeometric and
  discrete uniform quantiles have bounded support and are unchanged.

  Results for every valid argument are unchanged: all 266 integration examples produce identical
  output before and after, apart from the functions that draw random numbers.

- **Integer results above INT64_MAX turned negative**: `stat_n_t1()`,
  `stat_n_t2()`, `stat_n_prop()`, `stat_n_moe_prop()`, `stat_n_moe_mean()`,
  `stat_poisson_quantile()`, `stat_geometric_quantile()` and
  `stat_nbinom_quantile()` cast statcpp's unsigned result straight to a signed
  64-bit integer, so a result above 9223372036854775807 came back negative
  (for example `stat_n_moe_mean(1.0, 1.767e9, 0.95)`). Such a result now raises
  an SQL error. The same applies to the draws of `stat_poisson_rand()`,
  `stat_geometric_rand()` and `stat_nbinom_rand()`: statcpp limits their mean
  to below 2^63, but a single draw can exceed INT64_MAX (about half of the
  draws of `stat_poisson_rand(9.2233720368e18)` came back negative).

### Dependencies

- **statcpp**: v0.8.0 -> v0.8.1, which fixes two random-number functions under
  GCC's standard library (libstdc++). No source change was needed in this
  library. macOS (libc++) was not affected by either.
  - **`stat_geometric_rand()`**: statcpp drew it with
    `std::geometric_distribution`, which libstdc++ computes from `log(1.0 - p)`;
    for p below about 1.1e-16 that is 0, so every draw was undefined behaviour
    (`stat_geometric_rand(2.2e-18)` gave 0 on arm64 and raised the INT64_MAX
    error on the x86-64 CI of DuckDB-stats), and near p = 1e-16 the mean was 10%
    low. statcpp 0.8.1 draws by inversion with `log1p(-p)`, so the draws differ
    from before on every platform.
  - **`stat_nbinom_rand()` never returned**: near its limit
    (`stat_nbinom_rand(1, 1.087e-19)`) the gamma draw that is the Poisson mean
    exceeded 2^64 with probability 13%, and libstdc++'s
    `std::poisson_distribution` then never returned. Such a draw now raises
    "result is too large to represent". Draws for ordinary parameters are
    unchanged.

  Both were found by building the Google Test suite with GCC: the test
  `RandDrawBelowInt64MaxIsReturned` failed and `RandDrawAboveInt64MaxRaisesSqlError`
  hung. The suite passes under g++-16 and Apple Clang with v0.8.1.
- **statcpp**: v0.5.1 -> v0.8.0, which takes in the statistical corrections of
  statcpp 0.6.0, 0.7.0 and 0.8.0. No source change was needed in this library.
  Most results differ only in the last digits; the following change for the
  arguments shown (checked against R where R defines the value):
  - **New SQL errors.** `stat_shapiro_wilk()` and `stat_ks_test()` on data
    containing `Inf` or `-Inf`; they used to report such data as normal
    (W = 1, p = 1 and D = 0, p = 1). `stat_poisson_cdf()`,
    `stat_poisson_quantile()` and the gamma and chi-square CDF and quantile
    for a mean or shape of about 2^53 or more, near the mean; they used to
    return `NULL` or an unchecked value (`stat_poisson_quantile(0.5, 1e17)`).
    Data with zero variance up to rounding, as R's `t.test()` decides:
    `stat_t_test()` and `stat_t_test_paired()` (`{0.1, 0.1, 0.1}` gave
    t = 1.0e16, p = 0), `stat_population_skewness()` (gave -1),
    `stat_pearson_r()` and `stat_permutation_corr()` with a constant column
    (gave 0 and p = 0.000999). `stat_kendall_tau()` when every value of a
    column is tied (gave 0). `stat_poisson_rand()`, `stat_geometric_rand()`
    and `stat_nbinom_rand()` when the mean is 2^63 or more (gave -1), and
    `stat_nbinom_rand()` with `r = 9e999` (Inf) and `stat_binomial_rand()`
    with n above 2^53, which never returned.
  - **`stat_tukey_hsd()`**: the studentized range quantile is accurate for
    many groups, so the intervals and decisions match R's `TukeyHSD()` (an
    example with 20 groups of 51 values: 49 significant pairs, formerly 0).
  - **`stat_rolling_mean()` / `stat_rolling_sum()`**: only the windows
    containing an `Inf` are affected, as for `stat_moving_avg()`. Every later
    window used to be `NULL`.
  - **`stat_bin_freq()`**: bin sizes differ by at most one (10 values in
    3 bins: 4 3 3, formerly 4 4 2; 9 values in 4 bins: 3 2 2 2, formerly
    3 3 3 0). The larger bins are spread out: 10 values in 4 bins give
    3 2 3 2.
  - **`stat_percentile()` / `stat_quartile()`**: a position exactly on an order
    statistic next to an `Inf` returns that value (`{1, 2, Inf}`: median 2,
    formerly `NULL`).
  - **`stat_kendall_tau()`**: two equal infinite values count as a tie (0.9487
    instead of 0.8 for `x = {1, 2, 3, Inf, Inf}`, `y = 1..5`).
  - **`stat_weighted_mean()`**: a term with zero weight is left out, even when
    its value is infinite (`{Inf, 1, 2}` with weights `{0, 1, 1}`: 1.5,
    formerly `NULL`).
  - **`stat_weighted_median()` / `stat_weighted_percentile()`**: a cumulative
    weight of exactly one half gives the mean of the two middle values
    (`{1, 2, 3, 4}` with weights `{0.3, 0.4, 0.4, 0.3}`: 2.5, formerly 3), and
    a value with zero weight takes no part (`{1, 2, 3}` with weights
    `{1, 0, 1}`, p = 0.5: 2, formerly 1.5).
  - **`stat_shapiro_wilk()`**: n <= 5 matches R's `shapiro.test()`
    (`{1, 2, 3, 4, 12}`: W = 0.7868, p = 0.0630, formerly W = 0.7714,
    p = 0.0464).
  - **`stat_pearson_r()`**: values near 1e100 no longer underflow to 0.
  - **`stat_levene()`**: without spread within any group, F is infinite and
    the result is `"statistic": null`, `"p_value": 0` (formerly F = 0, p = 1).
  - **`stat_minkowski_dist()`**: `p = 9e999` (Inf) gives the Chebyshev
    distance. It used to return 1 for any input.
  - **`stat_wilcoxon()`**: a statistic exactly at its null mean gives p = 1
    (`val` 1-10 against 5.5: formerly 0.959).
  - **`stat_ks_test()`**: for n > 100 the p-value scales D by (n / 100)^0.49,
    as Dallal and Wilkinson prescribe; the p-values of large samples used to be
    too small.
  - **Quantiles**: `stat_t_quantile()` keeps its relative accuracy in the tails
    (`stat_t_quantile(1e-12, 10)`: -40.532, formerly -26.33);
    `stat_nbinom_quantile(0.001, 10, 10 / (10 + 1e7))` gives 2960517 (formerly
    1227822); `stat_geometric_quantile(0.5, 5e-20)` raises the INT64_MAX error
    instead of returning 0. A probability exactly at a step of a discrete CDF
    gives the smallest k with CDF(k) >= p, as R does
    (`stat_binomial_quantile(0.5, 7, 0.5)`: 3, formerly 4; likewise
    `stat_poisson_quantile()` and `stat_geometric_quantile()`). The tails of
    `stat_beta_quantile()` and `stat_f_quantile()` are accurate
    (`stat_f_quantile(0.99, 1, 0.1)`: 2.699e38, formerly 9.56e14).
  - **CDFs and exact tests**: `stat_poisson_cdf(0, 50)` gives 1.93e-22
    (formerly 0); the binomial and gamma CDFs with shapes of about 1e4 or more
    are accurate (`stat_binomial_cdf(5000000, 10000000, 0.5)`: 0.50012614,
    formerly 0.4726; R gives 0.50012616, a relative difference of 3e-8);
    `stat_fisher_exact(100, 0, 0, 100)` gives p = 2.2e-59 (formerly 9.3e-11).

  The 266 integration examples produce the same output apart from the
  functions that draw random numbers, `stat_wilcoxon()` above and relative
  differences of 1e-10 or less (22 lines). Google Test: 472 cases. Two
  existing tests were updated (the rolling window after an `Inf`, and the
  INT64_MAX error now checked with `stat_geometric_quantile()`), 27 new ones
  cover the changes above, and two cover the random draws above INT64_MAX.
- **statcpp**: v0.5.0 -> v0.5.1, a security release that fixes
  out-of-bounds reads, undefined behaviour and a hang. Results for valid
  arguments are unchanged. Arguments that used to give undefined results now
  raise an SQL error:
  - `stat_bin_width()` with Inf in the data. A finite range too wide for a
    double is now binned correctly;
  - `stat_n_t1()`, `stat_n_t2()`, `stat_n_prop()`, `stat_n_moe_prop()` and
    `stat_n_moe_mean()` when the sample size cannot be represented, for
    example for an effect size or margin of error close to 0;
  - `stat_poisson_quantile()` and `stat_nbinom_quantile()` with an infinite
    parameter.

  `stat_duniform_pmf()`, `stat_duniform_cdf()` and `stat_duniform_quantile()`
  now give correct results when `b - a` overflows a 64-bit integer, and
  `stat_beta_rand()` no longer hangs for extremely small shape parameters.
- **statcpp**: v0.4.0 -> v0.5.0, which handles missing values (NaN) as R does
  throughout. In this library NaN reaches statcpp only in the window functions,
  where `NULL` rows are passed as NaN; the aggregate and scalar functions skip
  `NULL` before calling statcpp, and SQLite stores NaN as `NULL`. Of the 26
  window functions, four change their result, and only for data containing
  `NULL` or `Inf`:
  - **`stat_rolling_min()` / `stat_rolling_max()`**: a window containing `NULL`
    now returns `NULL`. It used to depend on where the `NULL` was in the window.
  - **`stat_moving_avg()`**: only the windows containing `NULL` or `Inf` are
    affected. A single `NULL` or `Inf` used to make every later window `NULL`.
  - **`stat_fillna_median()`**: fills with the median of the observed values. It
    used to compute the median of the unsorted values, filling
    `{9, NULL, 1, 5, 3}` with 3 instead of 4.

  All other SQL functions give identical results, checked over the 26 window
  functions on data with `NULL` and `Inf` and over the 266 integration examples.
  No source change was needed for the upgrade itself. Google Test: 428 cases,
  including four new ones for the changes above.

- **statcpp**: v0.3.0 -> v0.4.0. The upgrade changes the value returned by four SQL functions;
  no source change was needed in this library. All 388 Google Test cases and all 266 integration
  examples still pass.
  - **`stat_ks_test()`**: The Lilliefors p-value is now computed from the Dallal and Wilkinson
    (1986) analytic approximation instead of the previous `2 exp(-2 d_adj^2)` form. The old
    formula understated the p-value badly in the upper range: for `val` 1-10 it returned
    `0.0970` where the correct value is `1`. Samples that are consistent with normality are no
    longer reported near the 0.05 threshold. Decisions at p <= 0.10 are unaffected in direction.
  - **`stat_shapiro_wilk()`**: For a sample with W at or extremely close to 1, the upstream
    sentinel used to yield p = 0.00135 -- rejecting normality for perfectly normal data. It now
    yields p -> 1. Ordinary samples are unaffected.
  - **`stat_norm_cdf()` / `stat_normal_cdf()`**: Evaluated through `erfc` instead of
    `0.5 (1 + erf(x / sqrt(2)))`, which cancelled catastrophically in the left tail. The old form
    lost all significance below x = -5.8 and underflowed to exactly 0 below x = -8.33;
    `stat_norm_cdf(-9.0)` returned `0.0` and now returns `1.1285884059538e-19`. Values near the
    centre move by at most one or two units in the last place.
  - **Upper-tail p-values** of `stat_z_test()`, `stat_z_test_prop()`, `stat_z_test_prop2()`,
    `stat_mann_whitney()`, `stat_wilcoxon()` and the power functions are now formed with the
    survival function rather than by subtracting the CDF from 1, so they stay accurate far into
    the tail. In the ordinary range the change is at the last digit.
  - **`stat_poisson_quantile()` / `stat_nbinom_quantile()` at p = 1.0**: These have unbounded
    support, so there is no finite quantile. Upstream previously cast an infinite value to an
    unsigned integer, which is undefined behaviour; it now returns the largest representable
    value. Through the SQL wrapper this surfaces as `-1` rather than the former indeterminate
    figure (`-1000001` on this platform).

### Documentation

- **statcpp 0.8.0**: `doc/nan_notes.md` and `doc/ref/window_functions.md` describe
  the new handling of `Inf` in rolling windows; `doc/ref/parameterized_aggregates.md`,
  `complex_aggregates.md`, `two_column_aggregates.md` and `scalar_distributions.md`
  note the new errors and values listed under Dependencies (all with `-ja.md`).
  The README files, `cmake/statcpp.cmake` and `cmake/statcppCmake.md` / `-jp.md`
  name statcpp v0.8.0 and its 390 functions.
- **`doc/nan_notes.md` / `-ja.md`** (new): how the SQL functions treat `NULL`,
  NaN and Inf. Covers what SQLite can store (NaN becomes `NULL`), the
  aggregates (`NULL` rows skipped, a NaN or Inf result returned as `NULL`), the
  parameters and scalar arguments (`NULL` is read as 0, not as the default),
  the window functions by kind, and Inf in rolling windows. Linked from the
  function reference, the README and the mkdocs navigation.
- **`doc/ref/parameterized_aggregates.md` / `-ja.md`**: Documented the range of validity of the
  `stat_ks_test()` p-value -- the underlying approximation is published for p <= 0.10, so a value
  above that (frequently exactly 1) indicates consistency with normality rather than an accurate
  probability.
- **`cmake/statcpp.cmake`, `README.md`, `README-ja.md`, `doc/index.md`**: Corrected the statcpp
  function count from 524 to 386, matching the count published upstream in statcpp 0.4.0. The 249
  SQL functions this extension exposes are unchanged.
- **Tested environments** (`README.md` / `README-ja.md`): The macOS and Ubuntu
  entries now give the full compiler versions, Apple clang 21.0.0 (clang-2100.4.1.1)
  and Ubuntu 24.04 g++-13 13.3.0 (previously "Ubuntu + GCC 13"). The Windows entry
  is unchanged.
- **Acknowledgments** (`README.md` / `README-ja.md`): Rewrote the description of
  AI use. It now names Claude Code for VS Code Opus 5.5 Medium and OpenAI
  ChatGPT 6.2 Sol and lists what they were used for. The Claude Code Opus
  4.5/4.6, ChatGPT 5.2 and LM Studio gemma-2-27b entries were removed; the
  statcpp entry is kept.

### Added

- **Windows (MSVC) support**: The extension now builds and runs on Windows with MSVC (Visual Studio 2022+).
  - `ext_funcs.dll` is produced on Windows alongside `.dylib` (macOS) and `.so` (Linux).
  - `__declspec(dllexport)` added to `sqlite3_ext_funcs_init` for proper DLL export.
  - `RUNTIME_OUTPUT_DIRECTORY` added for correct `.dll` placement with the Visual Studio generator.
  - Compiler flags conditioned on `$<CXX_COMPILER_ID:MSVC>`: `/O2 /W4`, `/utf-8`, `/EHsc`, `NOMINMAX`.
  - Post-build steps (`compile_commands.json` copy, `.cache` removal) guarded with `if(NOT CMAKE_GENERATOR MATCHES "Visual Studio")`.
  - `EXT_FUNCS_PATH` changed to `$<TARGET_FILE:ext_funcs>` to resolve the correct path across generators and configurations.
  - CI matrix extended with `windows-latest` runner.
- **`tests/window_functions_test.cpp`**: Added `#include <algorithm>` (required for `std::sort` on MSVC).

### Known Limitations

- **Google Test suite (`-DSTAT_TESTS=ON`) is not supported on Windows (MSVC)** due to DLL boundary issues with dynamically linked GTest. Integration tests (`a.out.exe`, 266 tests) are fully supported.

## [0.2.0] - 2026-03-13

### Changed

- **`ext_funcs.cpp` — `calc_ks_test()`**: Updated internal call from `statcpp::ks_test_normal()` to `statcpp::lilliefors_test()` to follow the upstream rename in statcpp. The SQL function name `stat_ks_test()` is unchanged.
- **`ext_funcs.cpp` — Bootstrap functions**: Changed the `n_bootstrap` guard from `n == 0` to `n < 2` to prevent `std::invalid_argument` when `n_bootstrap` is 0 or 1. Falls back to `n = 1000` when `n < 2`.
- **`ext_funcs.cpp` — Weighted functions**: Migrated from deprecated 3-argument weighted API to new 4-argument overloads (with `weight_last`).

### Documentation

- **`function_reference.md` / `function_reference-ja.md`**: Updated `stat_ks_test` description from "KS test" to "Lilliefors test".
- **`sqlite3lib_LOAD_EXTENSION.md` / `sqlite3lib_LOAD_EXTENSION-ja.md`**: Updated `stat_ks_test` description from "KS test" to "Lilliefors test".
- **`ref/parameterized_aggregates.md` / `ref/parameterized_aggregates-ja.md`**: Rewrote `stat_ks_test` section to clarify that the function performs a Lilliefors test.

### Dependencies

- **statcpp**: v0.2.0
