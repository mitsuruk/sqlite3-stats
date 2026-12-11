# Window Functions (26 Functions)

Full-scan window functions. Each function returns one value per row. Do not use `GROUP BY`; calculations are performed within the window frame.

Call them with an `OVER` clause that orders the rows and spans the whole
partition. The examples name that window once with SQLite's `WINDOW` clause:

```sql
SELECT date, stat_rolling_mean(price, 3) OVER w
FROM stock_prices
WINDOW w AS (ORDER BY date ROWS BETWEEN UNBOUNDED PRECEDING AND UNBOUNDED FOLLOWING)
ORDER BY date;
```

Without `OVER` the function runs as an aggregate and returns a single row. With
`OVER ()` SQLite reuses the first row's value for every row (see
[Multiple Testing Corrections](#multiple-testing-corrections)).

← [Function Reference](../function_reference.md)

---

## Rolling Statistics

> **Note**: All functions in this category are implemented as **window functions** (full-scan type). Each returns one value per row. Do not use `GROUP BY`.
>
> Row i holds the window that ends at row i (the most recent n values). A
> window that contains a `NULL` row returns `NULL`; the other windows are
> unaffected.

### stat_rolling_mean

Computes the **rolling mean** (moving average). Returns the average of the most recent n values within the specified window size for each row.

**Syntax**: `stat_rolling_mean(column, window_size)`

| Parameter | Description |
|---|---|
| `window_size` | Window size (integer) |

> Leading rows with fewer values than the window size return `NULL`.

```sql
-- 3-day rolling mean
SELECT date, price,
       stat_rolling_mean(price, 3) OVER w AS rolling_avg
FROM stock_prices
WINDOW w AS (ORDER BY date ROWS BETWEEN UNBOUNDED PRECEDING AND UNBOUNDED FOLLOWING)
ORDER BY date;

-- Smoothing with a 7-day moving average
SELECT timestamp, value,
       stat_rolling_mean(value, 7) OVER w AS smoothed
FROM sensor_data
WINDOW w AS (ORDER BY timestamp ROWS BETWEEN UNBOUNDED PRECEDING AND UNBOUNDED FOLLOWING)
ORDER BY timestamp;
```

---

### stat_rolling_std

Computes the **rolling standard deviation**.

**Syntax**: `stat_rolling_std(column, window_size)`

```sql
SELECT date, price,
       stat_rolling_std(price, 5) OVER w AS rolling_volatility
FROM stock_prices
WINDOW w AS (ORDER BY date ROWS BETWEEN UNBOUNDED PRECEDING AND UNBOUNDED FOLLOWING)
ORDER BY date;
```

---

### stat_rolling_min

Computes the **rolling minimum**.

**Syntax**: `stat_rolling_min(column, window_size)`

```sql
SELECT date, price,
       stat_rolling_min(price, 20) OVER w AS min_20d
FROM stock_prices
WINDOW w AS (ORDER BY date ROWS BETWEEN UNBOUNDED PRECEDING AND UNBOUNDED FOLLOWING)
ORDER BY date;
```

---

### stat_rolling_max

Computes the **rolling maximum**.

**Syntax**: `stat_rolling_max(column, window_size)`

```sql
SELECT date, price,
       stat_rolling_max(price, 20) OVER w AS max_20d
FROM stock_prices
WINDOW w AS (ORDER BY date ROWS BETWEEN UNBOUNDED PRECEDING AND UNBOUNDED FOLLOWING)
ORDER BY date;
```

---

### stat_rolling_sum

Computes the **rolling sum**.

**Syntax**: `stat_rolling_sum(column, window_size)`

```sql
-- 7-day cumulative sales
SELECT date, sales,
       stat_rolling_sum(sales, 7) OVER w AS weekly_total
FROM daily_sales
WINDOW w AS (ORDER BY date ROWS BETWEEN UNBOUNDED PRECEDING AND UNBOUNDED FOLLOWING)
ORDER BY date;
```

---

## Moving Averages

### stat_moving_avg

Computes the **simple moving average** (SMA). Equivalent to
`stat_rolling_mean`, including for windows that contain `NULL` or `Inf`.

Before statcpp 0.8.0 the two differed after an `Inf` value: `stat_rolling_mean`
differenced a running sum, so every window after an `Inf` returned `NULL`. Both
now sum each window separately, as R's `stats::filter()` does.

**Syntax**: `stat_moving_avg(column, window_size)`

```sql
SELECT date, close_price,
       stat_moving_avg(close_price, 20) OVER w AS sma_20
FROM stocks
WINDOW w AS (ORDER BY date ROWS BETWEEN UNBOUNDED PRECEDING AND UNBOUNDED FOLLOWING)
ORDER BY date;
```

---

### stat_ema

Computes the **exponential moving average** (EMA). A moving average that places greater weight on more recent data.

$$\text{EMA}_t = \alpha \cdot x_t + (1-\alpha) \cdot \text{EMA}_{t-1}, \quad \alpha = \frac{2}{\text{span}+1}$$

**Syntax**: `stat_ema(column, span)`

| Parameter | Description |
|---|---|
| `span` | Span (integer). Same convention as pandas `ewm(span=N)` |

```sql
-- 12-day EMA (alpha = 2/13 ≈ 0.154)
SELECT date, close_price,
       stat_ema(close_price, 12) OVER w AS ema_12
FROM stocks
WINDOW w AS (ORDER BY date ROWS BETWEEN UNBOUNDED PRECEDING AND UNBOUNDED FOLLOWING)
ORDER BY date;

-- Comparing SMA and EMA
SELECT date, close_price,
       stat_moving_avg(close_price, 20) OVER w AS sma_20,
       stat_ema(close_price, 20) OVER w AS ema_20
FROM stocks
WINDOW w AS (ORDER BY date ROWS BETWEEN UNBOUNDED PRECEDING AND UNBOUNDED FOLLOWING)
ORDER BY date;
```

---

## Rank

### stat_rank

Performs **rank transformation**. Returns the rank for each row's value. Tied values receive the average rank. NULL rows return NULL.

**Syntax**: `stat_rank(column)`

```sql
-- Ranking scores
SELECT name, score,
       stat_rank(score) OVER w AS rank
FROM students
WINDOW w AS (ORDER BY name ROWS BETWEEN UNBOUNDED PRECEDING AND UNBOUNDED FOLLOWING)
ORDER BY name;
```

---

## Missing Value Imputation

### stat_fillna_mean

Fills NULL values with the **mean of non-NULL values**.

**Syntax**: `stat_fillna_mean(column)`

```sql
SELECT id, value,
       stat_fillna_mean(value) OVER w AS filled
FROM measurements
WINDOW w AS (ORDER BY id ROWS BETWEEN UNBOUNDED PRECEDING AND UNBOUNDED FOLLOWING)
ORDER BY id;
```

---

### stat_fillna_median

Fills NULL values with the **median of non-NULL values**.

**Syntax**: `stat_fillna_median(column)`

```sql
SELECT id, value,
       stat_fillna_median(value) OVER w AS filled
FROM measurements
WINDOW w AS (ORDER BY id ROWS BETWEEN UNBOUNDED PRECEDING AND UNBOUNDED FOLLOWING)
ORDER BY id;
```

---

### stat_fillna_ffill

Fills NULL values with the **most recent non-NULL value** (forward fill). Leading NULLs remain NULL.

**Syntax**: `stat_fillna_ffill(column)`

```sql
-- Forward fill for time series data
SELECT timestamp, sensor_value,
       stat_fillna_ffill(sensor_value) OVER w AS filled
FROM sensor_data
WINDOW w AS (ORDER BY timestamp ROWS BETWEEN UNBOUNDED PRECEDING AND UNBOUNDED FOLLOWING)
ORDER BY timestamp;
```

---

### stat_fillna_bfill

Fills NULL values with the **next non-NULL value** (backward fill). Trailing NULLs remain NULL.

**Syntax**: `stat_fillna_bfill(column)`

```sql
SELECT timestamp, sensor_value,
       stat_fillna_bfill(sensor_value) OVER w AS filled
FROM sensor_data
WINDOW w AS (ORDER BY timestamp ROWS BETWEEN UNBOUNDED PRECEDING AND UNBOUNDED FOLLOWING)
ORDER BY timestamp;
```

---

### stat_fillna_interp

Fills NULL values using **linear interpolation**. Linearly interpolates between the surrounding non-NULL values.

**Syntax**: `stat_fillna_interp(column)`

```sql
-- Linear interpolation for time series missing values
SELECT timestamp, temperature,
       stat_fillna_interp(temperature) OVER w AS interpolated
FROM hourly_data
WINDOW w AS (ORDER BY timestamp ROWS BETWEEN UNBOUNDED PRECEDING AND UNBOUNDED FOLLOWING)
ORDER BY timestamp;
```

---

## Encoding / Binning

### stat_label_encode

Performs **label encoding** on values. Assigns integers starting from 0 to the
distinct values in order of first appearance (in the window's `ORDER BY` order).
The argument is numeric; a text value is read as 0, so encode text categories
as numbers first.

**Syntax**: `stat_label_encode(column)`

```sql
-- Number the distinct category codes
SELECT id, region_code,
       stat_label_encode(region_code) OVER w AS encoded
FROM products
WINDOW w AS (ORDER BY id ROWS BETWEEN UNBOUNDED PRECEDING AND UNBOUNDED FOLLOWING)
ORDER BY id;
-- region_code = 30, 10, 20, 30 → 0, 1, 2, 0 (order of first appearance)
```

---

### stat_bin_width

Performs **equal-width binning**. Divides the value range into n equal-width bins and returns the bin number (0 to n-1) each value belongs to.

**Syntax**: `stat_bin_width(column, n_bins)`

| Parameter | Description |
|---|---|
| `n_bins` | Number of bins (integer) |

```sql
-- Classify ages into 5 bins
SELECT name, age,
       stat_bin_width(age, 5) OVER w AS age_group
FROM customers
WINDOW w AS (ORDER BY name ROWS BETWEEN UNBOUNDED PRECEDING AND UNBOUNDED FOLLOWING)
ORDER BY name;
```

---

### stat_bin_freq

Performs **equal-frequency binning** (quantile binning). Divides into n bins so that each bin contains approximately the same number of records.

**Syntax**: `stat_bin_freq(column, n_bins)`

| Parameter | Description |
|---|---|
| `n_bins` | Number of bins (integer) |

The value of rank *i* (0-based, ties in input order) goes to bin
floor(*i* × `n_bins` / *n*), so bin sizes differ by at most one: 10 values in
3 bins give sizes 4 3 3, and 9 values in 4 bins give 3 2 2 2. Before
statcpp 0.8.0 the whole shortfall fell on the last bins (4 4 2 and 3 3 3 0).
The larger bins are spread out rather than put first: 10 values in 4 bins give
3 2 3 2.

```sql
-- Binning based on quartiles
SELECT name, income,
       stat_bin_freq(income, 4) OVER w AS income_quartile
FROM households
WINDOW w AS (ORDER BY name ROWS BETWEEN UNBOUNDED PRECEDING AND UNBOUNDED FOLLOWING)
ORDER BY name;
```

---

## Time Series Transformations

### stat_lag

Applies a **lag** (delay). Returns the value from k rows earlier. The first k rows return NULL.

**Syntax**: `stat_lag(column, k)`

| Parameter | Description |
|---|---|
| `k` | Lag amount (integer, positive value) |

```sql
-- Get the previous period's value
SELECT date, price,
       stat_lag(price, 1) OVER w AS prev_price,
       price - stat_lag(price, 1) OVER w AS price_change
FROM stock_prices
WINDOW w AS (ORDER BY date ROWS BETWEEN UNBOUNDED PRECEDING AND UNBOUNDED FOLLOWING)
ORDER BY date;
```

---

### stat_diff

Computes **differencing**. Applies differencing of the specified order. The first `order` rows return NULL.

**Syntax**: `stat_diff(column, order)`

| Parameter | Description |
|---|---|
| `order` | Order of differencing (integer) |

```sql
-- First-order differencing (day-over-day change)
SELECT date, price,
       stat_diff(price, 1) OVER w AS daily_change
FROM stock_prices
WINDOW w AS (ORDER BY date ROWS BETWEEN UNBOUNDED PRECEDING AND UNBOUNDED FOLLOWING)
ORDER BY date;

-- Second-order differencing (acceleration)
SELECT date, value,
       stat_diff(value, 2) OVER w AS acceleration
FROM time_series
WINDOW w AS (ORDER BY date ROWS BETWEEN UNBOUNDED PRECEDING AND UNBOUNDED FOLLOWING)
ORDER BY date;
```

---

### stat_seasonal_diff

Computes **seasonal differencing**. Returns the difference from the value `period` rows earlier. The first `period` rows return NULL.

**Syntax**: `stat_seasonal_diff(column, period)`

| Parameter | Description |
|---|---|
| `period` | Seasonal period (integer) |

```sql
-- Year-over-year comparison (monthly data, period 12)
SELECT month, sales,
       stat_seasonal_diff(sales, 12) OVER w AS yoy_change
FROM monthly_sales
WINDOW w AS (ORDER BY month ROWS BETWEEN UNBOUNDED PRECEDING AND UNBOUNDED FOLLOWING)
ORDER BY month;

-- Week-over-week same-day comparison (daily data, period 7)
SELECT date, visitors,
       stat_seasonal_diff(visitors, 7) OVER w AS wow_change
FROM daily_traffic
WINDOW w AS (ORDER BY date ROWS BETWEEN UNBOUNDED PRECEDING AND UNBOUNDED FOLLOWING)
ORDER BY date;
```

---

## Outlier Detection

### stat_outliers_iqr

Detects outliers using the **IQR method**. Values below Q1 - 1.5*IQR or above Q3 + 1.5*IQR are flagged as outliers (1.0); all others are flagged as normal (0.0). NULL rows return NULL.

**Syntax**: `stat_outliers_iqr(column)`

```sql
-- Add outlier flags
SELECT id, value,
       stat_outliers_iqr(value) OVER w AS is_outlier
FROM measurements
WINDOW w AS (ORDER BY id ROWS BETWEEN UNBOUNDED PRECEDING AND UNBOUNDED FOLLOWING)
ORDER BY id;

-- Mean excluding outliers
SELECT stat_mean(value) AS mean_without_outliers
FROM (
    SELECT value, stat_outliers_iqr(value) OVER w AS is_outlier
    FROM measurements
    WINDOW w AS (ORDER BY id ROWS BETWEEN UNBOUNDED PRECEDING AND UNBOUNDED FOLLOWING)
)
WHERE is_outlier = 0.0;
```

---

### stat_outliers_zscore

Detects outliers using the **Z-score method**. Values with |z| > 3 are flagged as outliers (1.0).

**Syntax**: `stat_outliers_zscore(column)`

```sql
SELECT id, value,
       stat_outliers_zscore(value) OVER w AS is_outlier
FROM measurements
WINDOW w AS (ORDER BY id ROWS BETWEEN UNBOUNDED PRECEDING AND UNBOUNDED FOLLOWING)
ORDER BY id;
```

---

### stat_outliers_mzscore

Detects outliers using the **modified Z-score method**. A robust method that uses the median and MAD. Values with |modified Z-score| > 3.5 are flagged as outliers (1.0).

**Syntax**: `stat_outliers_mzscore(column)`

```sql
-- Robust outlier detection
SELECT id, value,
       stat_outliers_mzscore(value) OVER w AS is_outlier
FROM measurements
WINDOW w AS (ORDER BY id ROWS BETWEEN UNBOUNDED PRECEDING AND UNBOUNDED FOLLOWING)
ORDER BY id;

-- Comparing 3 methods
SELECT id, value,
       stat_outliers_iqr(value) OVER w AS iqr,
       stat_outliers_zscore(value) OVER w AS zscore,
       stat_outliers_mzscore(value) OVER w AS mzscore
FROM measurements
WINDOW w AS (ORDER BY id ROWS BETWEEN UNBOUNDED PRECEDING AND UNBOUNDED FOLLOWING)
ORDER BY id;
```

---

## Robust Processing

### stat_winsorize

Performs **winsorization** (tail clipping). Clips extreme values at the specified percentile on both ends.

**Syntax**: `stat_winsorize(column, percentile)`

| Parameter | Description |
|---|---|
| `percentile` | Percentile for clipping (integer, e.g., 5 → clips at 5th and 95th percentiles) |

```sql
-- Winsorize at the 5th percentile
SELECT id, value,
       stat_winsorize(value, 5) OVER w AS winsorized
FROM measurements
WINDOW w AS (ORDER BY id ROWS BETWEEN UNBOUNDED PRECEDING AND UNBOUNDED FOLLOWING)
ORDER BY id;

-- Statistics after winsorization
SELECT stat_mean(w) AS winsorized_mean
FROM (
    SELECT stat_winsorize(value, 10) OVER win AS w
    FROM measurements
    WINDOW win AS (ORDER BY id ROWS BETWEEN UNBOUNDED PRECEDING AND UNBOUNDED FOLLOWING)
);
```

---

## Multiple Testing Corrections

| Function | Syntax | Description |
|---|---|---|
| `stat_bonferroni` | `stat_bonferroni(p)` | Bonferroni correction |
| `stat_bh_correction` | `stat_bh_correction(p)` | Benjamini-Hochberg (FDR) |
| `stat_holm_correction` | `stat_holm_correction(p)` | Holm (step-down) |

Takes a column of p-values and returns the multiplicity-adjusted p-value
**for each row**. Results match R's
`p.adjust(p, method = "bonferroni" / "BH" / "holm")`.

These are window functions rather than scalar functions because BH and Holm
**enforce monotonicity across the entire set of p-values**: BH takes a cumulative
minimum in descending p order, Holm a cumulative maximum in ascending order.
A scalar function that sees only one row cannot express this.

> **Important**: state the frame explicitly. With `OVER ()`, SQLite treats the frame
> as invariant, computes the result once and reuses it, so every row receives the
> first row's value. This applies to all full-scan window functions in this library.

**Syntax**:

```sql
stat_bh_correction(p) OVER (
    ORDER BY id ROWS BETWEEN UNBOUNDED PRECEDING AND UNBOUNDED FOLLOWING
)
```

**NULL handling**: NULL rows are excluded from the correction and remain
NULL in the output.

```sql
-- Apply FDR control across many test results
SELECT gene, p_value,
       stat_bh_correction(p_value) OVER (
           ORDER BY id ROWS BETWEEN UNBOUNDED PRECEDING AND UNBOUNDED FOLLOWING
       ) AS q_value
FROM gene_tests
ORDER BY p_value;

-- Keep only those significant after correction
SELECT * FROM (
    SELECT gene, p_value,
           stat_holm_correction(p_value) OVER (
               ORDER BY id ROWS BETWEEN UNBOUNDED PRECEDING AND UNBOUNDED FOLLOWING
           ) AS p_adj
    FROM gene_tests
) WHERE p_adj < 0.05;
```

To adjust a single p-value when the number of tests is known, use the
scalar form
[`stat_bonferroni(p, m)`](scalar_tests_helpers.md#multiple-testing-corrections).

---
