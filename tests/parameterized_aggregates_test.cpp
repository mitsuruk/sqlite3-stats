/**
 * @file parameterized_aggregates_test.cpp
 * @brief Tests for the parameterized aggregate functions (20 functions)
 *
 * Verifies normal values, empty tables and edge cases for the parameterized
 * aggregates such as stat_trimmed_mean, stat_percentile and stat_z_test.
 */

#include "test_helpers.hpp"

/// @brief Fixture for the parameterized aggregate function tests
class ParameterizedAggregates : public StatFuncTest {};

// =====================================================================
// 1. stat_trimmed_mean
// =====================================================================

/// @brief Normal case: 10% trimmed mean -> mean of 2-9 = 5.5
TEST_F(ParameterizedAggregates, TrimmedMeanNormal) {
    double result = query_double(
        db_, "SELECT stat_trimmed_mean(val, 0.1) FROM data");
    EXPECT_NEAR(result, 5.5, 1e-4);
}

/// @brief Empty table -> NULL
TEST_F(ParameterizedAggregates, TrimmedMeanEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_trimmed_mean(val, 0.1) FROM empty_data"));
}

/// @brief trim=0.0: no trimming -> the ordinary mean = 5.5
TEST_F(ParameterizedAggregates, TrimmedMeanNoTrim) {
    double result = query_double(
        db_, "SELECT stat_trimmed_mean(val, 0.0) FROM data");
    EXPECT_NEAR(result, 5.5, 1e-4);
}

// =====================================================================
// 2. stat_percentile
// =====================================================================

/// @brief Normal case: 50th percentile (the median) -> 5.5
TEST_F(ParameterizedAggregates, PercentileMedian) {
    double result = query_double(
        db_, "SELECT stat_percentile(val, 0.5) FROM data");
    EXPECT_NEAR(result, 5.5, 1e-4);
}

/// @brief 0th percentile (the minimum) -> 1.0
TEST_F(ParameterizedAggregates, PercentileMin) {
    double result = query_double(
        db_, "SELECT stat_percentile(val, 0.0) FROM data");
    EXPECT_NEAR(result, 1.0, 1e-4);
}

/// @brief 100th percentile (the maximum) -> 10.0
TEST_F(ParameterizedAggregates, PercentileMax) {
    double result = query_double(
        db_, "SELECT stat_percentile(val, 1.0) FROM data");
    EXPECT_NEAR(result, 10.0, 1e-4);
}

/// @brief Empty table -> NULL
TEST_F(ParameterizedAggregates, PercentileEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_percentile(val, 0.5) FROM empty_data"));
}

/// @brief Edge case: a position exactly on an order statistic next to +Inf returns that value
///        (R: quantile(c(1, 2, Inf), 0.5) = 2; NULL before statcpp 0.8.0)
TEST_F(ParameterizedAggregates, PercentileNextToInfinity) {
    exec_sql(db_, "CREATE TABLE pinf (val REAL)");
    exec_sql(db_, "INSERT INTO pinf VALUES (1),(2),(9e999)");
    EXPECT_DOUBLE_EQ(query_double(db_, "SELECT stat_percentile(val, 0.5) FROM pinf"), 2.0);
}

// =====================================================================
// 3. stat_quartile (returns JSON)
// =====================================================================

/// @brief Normal case: quartiles -> {"q1": 3.25, "q2": 5.5, "q3": 7.75}
TEST_F(ParameterizedAggregates, QuartileNormal) {
    std::string result = query_text(
        db_, "SELECT stat_quartile(val) FROM data");
    EXPECT_FALSE(result.empty());

    double q1 = json_double(db_, result, "$.q1");
    double q2 = json_double(db_, result, "$.q2");
    double q3 = json_double(db_, result, "$.q3");
    EXPECT_NEAR(q1, 3.25, 1e-4);
    EXPECT_NEAR(q2, 5.5, 1e-4);
    EXPECT_NEAR(q3, 7.75, 1e-4);
}

/// @brief Empty table -> NULL
TEST_F(ParameterizedAggregates, QuartileEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_quartile(val) FROM empty_data"));
}

// =====================================================================
// 4. stat_z_test (returns JSON)
// =====================================================================

/// @brief Normal case: mu0=mean -> z=0, p=1
TEST_F(ParameterizedAggregates, ZTestMeanEqualsNull) {
    std::string result = query_text(
        db_, "SELECT stat_z_test(val, 5.5, 3.0) FROM data");
    EXPECT_FALSE(result.empty());

    double statistic = json_double(db_, result, "$.statistic");
    double p_value = json_double(db_, result, "$.p_value");
    EXPECT_NEAR(statistic, 0.0, 1e-4);
    EXPECT_NEAR(p_value, 1.0, 1e-4);
}

/// @brief Empty table -> NULL
TEST_F(ParameterizedAggregates, ZTestEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_z_test(val, 5.5, 3.0) FROM empty_data"));
}

// =====================================================================
// 5. stat_t_test (returns JSON)
// =====================================================================

/// @brief Normal case: mu0=mean -> t=0, p=1, df=9
TEST_F(ParameterizedAggregates, TTestMeanEqualsNull) {
    std::string result = query_text(
        db_, "SELECT stat_t_test(val, 5.5) FROM data");
    EXPECT_FALSE(result.empty());

    double statistic = json_double(db_, result, "$.statistic");
    double p_value = json_double(db_, result, "$.p_value");
    double df = json_double(db_, result, "$.df");
    EXPECT_NEAR(statistic, 0.0, 1e-4);
    EXPECT_NEAR(p_value, 1.0, 1e-4);
    EXPECT_NEAR(df, 9.0, 1e-4);
}

/// @brief mu0=0: a null hypothesis far from the mean -> small p_value
TEST_F(ParameterizedAggregates, TTestSignificant) {
    std::string result = query_text(
        db_, "SELECT stat_t_test(val, 0) FROM data");
    EXPECT_FALSE(result.empty());

    double p_value = json_double(db_, result, "$.p_value");
    EXPECT_LT(p_value, 0.05);
}

/// @brief Empty table -> NULL
TEST_F(ParameterizedAggregates, TTestEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_t_test(val, 5.5) FROM empty_data"));
}

// =====================================================================
// 6. stat_chisq_gof_uniform (returns JSON)
// =====================================================================

/// @brief Normal case: chi-square test of uniformity against data2
TEST_F(ParameterizedAggregates, ChisqGofUniformNormal) {
    std::string result = query_text(
        db_, "SELECT stat_chisq_gof_uniform(val) FROM data2");
    EXPECT_FALSE(result.empty());

    double statistic = json_double(db_, result, "$.statistic");
    double p_value = json_double(db_, result, "$.p_value");
    EXPECT_TRUE(std::isfinite(statistic));
    EXPECT_TRUE(std::isfinite(p_value));
    EXPECT_GE(statistic, 0.0);
    EXPECT_GE(p_value, 0.0);
    EXPECT_LE(p_value, 1.0);
}

/// @brief Empty table -> NULL
TEST_F(ParameterizedAggregates, ChisqGofUniformEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_chisq_gof_uniform(val) FROM empty_data"));
}

// =====================================================================
// 7. stat_shapiro_wilk (returns JSON)
// =====================================================================

/// @brief Normal case: data(1-10) is close to normal -> p_value > 0.05
TEST_F(ParameterizedAggregates, ShapiroWilkNormal) {
    std::string result = query_text(
        db_, "SELECT stat_shapiro_wilk(val) FROM data");
    EXPECT_FALSE(result.empty());

    double statistic = json_double(db_, result, "$.statistic");
    double p_value = json_double(db_, result, "$.p_value");
    EXPECT_TRUE(std::isfinite(statistic));
    EXPECT_GT(p_value, 0.05);
}

/// @brief Empty table -> NULL
TEST_F(ParameterizedAggregates, ShapiroWilkEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_shapiro_wilk(val) FROM empty_data"));
}

// =====================================================================
// 8. stat_ks_test (returns JSON)
// =====================================================================

/// @brief Normal case: KS test against data(1-10)
TEST_F(ParameterizedAggregates, KsTestNormal) {
    std::string result = query_text(
        db_, "SELECT stat_ks_test(val) FROM data");
    EXPECT_FALSE(result.empty());

    double statistic = json_double(db_, result, "$.statistic");
    double p_value = json_double(db_, result, "$.p_value");
    EXPECT_TRUE(std::isfinite(statistic));
    EXPECT_TRUE(std::isfinite(p_value));
    EXPECT_GE(statistic, 0.0);
    EXPECT_GE(p_value, 0.0);
    EXPECT_LE(p_value, 1.0);
}

/// @brief Empty table -> NULL
TEST_F(ParameterizedAggregates, KsTestEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_ks_test(val) FROM empty_data"));
}

/// @brief Error case: an infinite value makes the normality tests raise an SQL error
///        (before statcpp 0.8.0 they reported W = 1, p = 1 and D = 0, p = 1)
TEST_F(ParameterizedAggregates, NormalityTestsRejectInfinity) {
    exec_sql(db_, "CREATE TABLE ninf (val REAL)");
    exec_sql(db_, "INSERT INTO ninf VALUES (1),(2),(3),(4),(9e999)");
    for (const char* sql : {
             "SELECT stat_shapiro_wilk(val) FROM ninf",
             "SELECT stat_ks_test(val) FROM ninf",
         }) {
        std::string msg = query_error(db_, sql);
        EXPECT_NE(msg.find("infinite"), std::string::npos) << sql << " -> actual: " << msg;
    }
}

// =====================================================================
// 9. stat_wilcoxon (returns JSON)
// =====================================================================

/// @brief Normal case: Wilcoxon signed-rank test against data(1-10)
TEST_F(ParameterizedAggregates, WilcoxonNormal) {
    std::string result = query_text(
        db_, "SELECT stat_wilcoxon(val, 5.5) FROM data");
    EXPECT_FALSE(result.empty());

    double statistic = json_double(db_, result, "$.statistic");
    double p_value = json_double(db_, result, "$.p_value");
    EXPECT_TRUE(std::isfinite(statistic));
    EXPECT_TRUE(std::isfinite(p_value));
    EXPECT_GE(p_value, 0.0);
    EXPECT_LE(p_value, 1.0);
}

/// @brief Empty table -> NULL
TEST_F(ParameterizedAggregates, WilcoxonEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_wilcoxon(val, 5.5) FROM empty_data"));
}

/// @brief Boundary: a statistic exactly at its null mean gives p = 1
///        (R: wilcox.test(1:10, mu = 5.5, exact = FALSE) gives V = 27.5, p = 1)
TEST_F(ParameterizedAggregates, WilcoxonAtNullMean) {
    std::string result = query_text(
        db_, "SELECT stat_wilcoxon(val, 5.5) FROM data");
    ASSERT_FALSE(result.empty());
    EXPECT_DOUBLE_EQ(json_double(db_, result, "$.statistic"), 27.5);
    EXPECT_DOUBLE_EQ(json_double(db_, result, "$.p_value"), 1.0);
}

// =====================================================================
// 10. stat_ci_mean (returns JSON)
// =====================================================================

/// @brief Normal case: 95% confidence interval -> lower < 5.5 < upper
TEST_F(ParameterizedAggregates, CiMeanNormal) {
    std::string result = query_text(
        db_, "SELECT stat_ci_mean(val, 0.95) FROM data");
    EXPECT_FALSE(result.empty());

    double lower = json_double(db_, result, "$.lower");
    double upper = json_double(db_, result, "$.upper");
    double point_estimate = json_double(db_, result, "$.point_estimate");
    EXPECT_NEAR(point_estimate, 5.5, 1e-4);
    EXPECT_LT(lower, 5.5);
    EXPECT_GT(upper, 5.5);
}

/// @brief Empty table -> NULL
TEST_F(ParameterizedAggregates, CiMeanEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_ci_mean(val, 0.95) FROM empty_data"));
}

// =====================================================================
// 11. stat_ci_mean_z (returns JSON)
// =====================================================================

/// @brief Normal case: z confidence interval with a known population stddev
TEST_F(ParameterizedAggregates, CiMeanZNormal) {
    std::string result = query_text(
        db_, "SELECT stat_ci_mean_z(val, 3.0, 0.95) FROM data");
    EXPECT_FALSE(result.empty());

    double point_estimate = json_double(db_, result, "$.point_estimate");
    double lower = json_double(db_, result, "$.lower");
    double upper = json_double(db_, result, "$.upper");
    EXPECT_NEAR(point_estimate, 5.5, 1e-4);
    EXPECT_LT(lower, 5.5);
    EXPECT_GT(upper, 5.5);
}

/// @brief Empty table -> NULL
TEST_F(ParameterizedAggregates, CiMeanZEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_ci_mean_z(val, 3.0, 0.95) FROM empty_data"));
}

// =====================================================================
// 12. stat_ci_var (returns JSON)
// =====================================================================

/// @brief Normal case: 95% confidence interval for the variance
TEST_F(ParameterizedAggregates, CiVarNormal) {
    std::string result = query_text(
        db_, "SELECT stat_ci_var(val, 0.95) FROM data");
    EXPECT_FALSE(result.empty());

    double lower = json_double(db_, result, "$.lower");
    double upper = json_double(db_, result, "$.upper");
    EXPECT_TRUE(std::isfinite(lower));
    EXPECT_TRUE(std::isfinite(upper));
    EXPECT_GT(lower, 0.0);
    EXPECT_GT(upper, lower);
}

/// @brief Empty table -> NULL
TEST_F(ParameterizedAggregates, CiVarEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_ci_var(val, 0.95) FROM empty_data"));
}

// =====================================================================
// 13. stat_moe_mean
// =====================================================================

/// @brief Normal case: margin of error -> a positive value (about 2.16)
TEST_F(ParameterizedAggregates, MoeMeanNormal) {
    double result = query_double(
        db_, "SELECT stat_moe_mean(val, 0.95) FROM data");
    EXPECT_TRUE(std::isfinite(result));
    EXPECT_GT(result, 0.0);
    EXPECT_NEAR(result, 2.16, 0.5);
}

/// @brief Empty table -> NULL
TEST_F(ParameterizedAggregates, MoeMeanEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_moe_mean(val, 0.95) FROM empty_data"));
}

// =====================================================================
// 14. stat_cohens_d
// =====================================================================

/// @brief Normal case: mu0=0 -> mean/sd ~ 5.5/3.028 ~ 1.816
TEST_F(ParameterizedAggregates, CohensDNormal) {
    double result = query_double(
        db_, "SELECT stat_cohens_d(val, 0) FROM data");
    EXPECT_TRUE(std::isfinite(result));
    EXPECT_GT(result, 0.0);
    EXPECT_NEAR(result, 1.816, 0.1);
}

/// @brief Empty table -> NULL
TEST_F(ParameterizedAggregates, CohensDEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_cohens_d(val, 0) FROM empty_data"));
}

// =====================================================================
// 15. stat_hedges_g
// =====================================================================

/// @brief Normal case: mu0=0 -> close to cohens_d, slightly smaller after the small-sample correction
TEST_F(ParameterizedAggregates, HedgesGNormal) {
    double result = query_double(
        db_, "SELECT stat_hedges_g(val, 0) FROM data");
    EXPECT_TRUE(std::isfinite(result));
    EXPECT_GT(result, 0.0);

    // Compare with Cohen's d: Hedges' g is slightly smaller after the small-sample correction
    double cohens_d = query_double(
        db_, "SELECT stat_cohens_d(val, 0) FROM data");
    EXPECT_LT(result, cohens_d);
}

/// @brief Empty table -> NULL
TEST_F(ParameterizedAggregates, HedgesGEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_hedges_g(val, 0) FROM empty_data"));
}

// =====================================================================
// 16. stat_acf_lag
// =====================================================================

/// @brief lag=0: autocorrelation -> always 1.0
TEST_F(ParameterizedAggregates, AcfLagZero) {
    double result = query_double(
        db_, "SELECT stat_acf_lag(val, 0) FROM data");
    EXPECT_NEAR(result, 1.0, 1e-4);
}

/// @brief lag=1: within the range -1 to 1
TEST_F(ParameterizedAggregates, AcfLagOne) {
    double result = query_double(
        db_, "SELECT stat_acf_lag(val, 1) FROM data");
    EXPECT_TRUE(std::isfinite(result));
    EXPECT_GE(result, -1.0);
    EXPECT_LE(result, 1.0);
}

/// @brief Empty table -> NULL
TEST_F(ParameterizedAggregates, AcfLagEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_acf_lag(val, 0) FROM empty_data"));
}

// =====================================================================
// 17. stat_biweight_midvar
// =====================================================================

/// @brief Normal case: returns a positive finite value
TEST_F(ParameterizedAggregates, BiweightMidvarNormal) {
    double result = query_double(
        db_, "SELECT stat_biweight_midvar(val, 9.0) FROM data");
    EXPECT_TRUE(std::isfinite(result));
    EXPECT_GT(result, 0.0);
}

/// @brief Empty table -> NULL
TEST_F(ParameterizedAggregates, BiweightMidvarEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_biweight_midvar(val, 9.0) FROM empty_data"));
}

// =====================================================================
// 18. stat_bootstrap_mean (returns JSON, non-deterministic)
// =====================================================================

/// @brief Normal case: estimate ~ 5.5 (tolerance +/-1.0)
TEST_F(ParameterizedAggregates, BootstrapMeanNormal) {
    std::string result = query_text(
        db_, "SELECT stat_bootstrap_mean(val, 500) FROM data");
    EXPECT_FALSE(result.empty());

    double estimate = json_double(db_, result, "$.estimate");
    double se = json_double(db_, result, "$.standard_error");
    EXPECT_NEAR(estimate, 5.5, 1.0);
    EXPECT_TRUE(std::isfinite(se));
    EXPECT_GT(se, 0.0);
}

/// @brief Empty table -> NULL
TEST_F(ParameterizedAggregates, BootstrapMeanEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_bootstrap_mean(val, 500) FROM empty_data"));
}

// =====================================================================
// 19. stat_bootstrap_median (returns JSON, non-deterministic)
// =====================================================================

/// @brief Normal case: estimate ~ 5.5 (tolerance +/-1.0)
TEST_F(ParameterizedAggregates, BootstrapMedianNormal) {
    std::string result = query_text(
        db_, "SELECT stat_bootstrap_median(val, 500) FROM data");
    EXPECT_FALSE(result.empty());

    double estimate = json_double(db_, result, "$.estimate");
    EXPECT_NEAR(estimate, 5.5, 1.0);
}

/// @brief Empty table -> NULL
TEST_F(ParameterizedAggregates, BootstrapMedianEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_bootstrap_median(val, 500) FROM empty_data"));
}

// =====================================================================
// 20. stat_bootstrap_stddev (returns JSON, non-deterministic)
// =====================================================================

/// @brief Normal case: estimate is a positive finite value
TEST_F(ParameterizedAggregates, BootstrapStddevNormal) {
    std::string result = query_text(
        db_, "SELECT stat_bootstrap_stddev(val, 500) FROM data");
    EXPECT_FALSE(result.empty());

    double estimate = json_double(db_, result, "$.estimate");
    EXPECT_TRUE(std::isfinite(estimate));
    EXPECT_GT(estimate, 0.0);
}

/// @brief Empty table -> NULL
TEST_F(ParameterizedAggregates, BootstrapStddevEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_bootstrap_stddev(val, 500) FROM empty_data"));
}

// =====================================================================
// Exception boundary: an invalid aggregate argument becomes a SQL error, not a crash
//
// In an aggregate the exception is thrown inside xFinal. Left uncaught it reaches
// std::terminate, and the aggregate state leaks as well.
// That the tests below run at all and return a value is itself the proof the guard works.
// =====================================================================

/// @brief Error case: percentile out of range -> SQL error (no abort)
TEST_F(ParameterizedAggregates, InvalidPercentileRaisesSqlError) {
    std::string msg = query_error(db_, "SELECT stat_percentile(val, 150) FROM data");
    EXPECT_NE(msg.find("p must be in"), std::string::npos) << "actual: " << msg;
}

/// @brief Error case: confidence level out of range -> SQL error (no abort)
TEST_F(ParameterizedAggregates, InvalidConfidenceRaisesSqlError) {
    std::string msg = query_error(db_, "SELECT stat_ci_mean(val, 1.5) FROM data");
    EXPECT_NE(msg.find("confidence must be in"), std::string::npos) << "actual: " << msg;
}

/// @brief Error case: trim ratio out of range -> SQL error (no abort)
TEST_F(ParameterizedAggregates, InvalidTrimProportionRaisesSqlError) {
    std::string msg = query_error(db_, "SELECT stat_trimmed_mean(val, 0.9) FROM data");
    EXPECT_NE(msg.find("proportion must be in"), std::string::npos) << "actual: " << msg;
}

/// @brief Error case: the same connection still runs aggregates after an out-of-range argument
TEST_F(ParameterizedAggregates, ConnectionSurvivesInvalidAggregateArgument) {
    query_error(db_, "SELECT stat_percentile(val, 150) FROM data");
    EXPECT_NEAR(query_double(db_, "SELECT stat_percentile(val, 0.5) FROM data"),
                5.5, 1e-9);
}

// =====================================================================
// NULL parameters (SQL convention: an unknown parameter gives NULL)
// =====================================================================

/// @brief A NULL parameter returns NULL instead of being read as 0
TEST_F(ParameterizedAggregates, NullParameterReturnsNull) {
    for (const char* sql : {
             // one column, numeric result
             "SELECT stat_percentile(val, NULL) FROM data",
             "SELECT stat_trimmed_mean(val, NULL) FROM data",
             // one column, JSON result
             "SELECT stat_t_test(val, NULL) FROM data",
             "SELECT stat_z_test(val, NULL, 1.0) FROM data",
             // two columns, numeric result
             "SELECT stat_weighted_percentile(val, wt, NULL) FROM wt_data",
             // two columns (value, group), JSON result
             "SELECT stat_tukey_hsd(val, grp, NULL) FROM grp_data",
         }) {
        EXPECT_TRUE(query_returns_null(db_, sql)) << sql;
    }
}

/// @brief Leaving an optional parameter out still uses its default
TEST_F(ParameterizedAggregates, OmittedParameterUsesDefault) {
    EXPECT_FALSE(query_returns_null(db_, "SELECT stat_tukey_hsd(val, grp) FROM grp_data"));
    EXPECT_NEAR(query_double(db_,
                    "SELECT json_extract(stat_tukey_hsd(val, grp), '$.alpha') FROM grp_data"),
                0.05, 1e-12);
}

// =====================================================================
// Results changed by statcpp 0.6.0 - 0.8.0
// =====================================================================

/// @brief Error case: data that are constant up to rounding raise an SQL error, as R's t.test
///        does (statcpp 0.5.1 returned t = 1.0e16 for {0.1, 0.1, 0.1})
TEST_F(ParameterizedAggregates, TTestConstantRaisesError) {
    exec_sql(db_, "CREATE TABLE c01 (val REAL)");
    exec_sql(db_, "INSERT INTO c01 VALUES (0.1),(0.1),(0.1)");
    std::string msg = query_error(db_, "SELECT stat_t_test(val, 0) FROM c01");
    EXPECT_NE(msg.find("zero variance"), std::string::npos) << msg;
}

/// @brief Edge case: small samples (n = 3 and n = 5) match R's shapiro.test
///        (statcpp 0.5.1 gave p = 0.7547 for n = 3, and W = 0.7714, p = 0.0464 for n = 5)
TEST_F(ParameterizedAggregates, ShapiroWilkSmallSamples) {
    exec_sql(db_, "CREATE TABLE sw3 (val REAL)");
    exec_sql(db_, "INSERT INTO sw3 VALUES (1),(2),(4)");
    exec_sql(db_, "CREATE TABLE sw5 (val REAL)");
    exec_sql(db_, "INSERT INTO sw5 VALUES (1),(2),(3),(4),(12)");
    std::string r3 = query_text(db_, "SELECT stat_shapiro_wilk(val) FROM sw3");
    std::string r5 = query_text(db_, "SELECT stat_shapiro_wilk(val) FROM sw5");
    // R: shapiro.test(c(1, 2, 4)) and shapiro.test(c(1, 2, 3, 4, 12))
    EXPECT_NEAR(json_double(db_, r3, "$.statistic"), 0.96428571428571419, 1e-12);
    EXPECT_NEAR(json_double(db_, r3, "$.p_value"), 0.63688684502896320, 1e-9);
    EXPECT_NEAR(json_double(db_, r5, "$.statistic"), 0.78682083391518398, 1e-9);
    EXPECT_NEAR(json_double(db_, r5, "$.p_value"), 0.063004502770892201, 1e-9);
}
