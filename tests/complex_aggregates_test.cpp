/**
 * @file complex_aggregates_test.cpp
 * @brief Tests for the complex aggregate functions (41 functions)
 *
 * Verifies normal values and empty tables for basic statistics with multiple
 * results, frequency distributions, two-sample tests, analysis of variance,
 * contingency tables, effect sizes, CI differences, survival analysis, resampling,
 */

#include "test_helpers.hpp"

/// @brief Fixture for the complex aggregate function tests
class ComplexAggregates : public StatFuncTest {};

// =====================================================================
// 1. stat_modes (returns JSON)
// =====================================================================

/// @brief Normal case: the mode of data2 -> [3.0]
TEST_F(ComplexAggregates, ModesNormal) {
    std::string result = query_text(
        db_, "SELECT stat_modes(val) FROM data2");
    EXPECT_FALSE(result.empty());
    // Integer values come back as "[3]"
    EXPECT_EQ(result, "[3]");
}

/// @brief Empty table -> NULL
TEST_F(ComplexAggregates, ModesEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_modes(val) FROM empty_data"));
}

// =====================================================================
// 2. stat_five_number_summary (returns JSON)
// =====================================================================

/// @brief Normal case: five-number summary of data(1-10)
TEST_F(ComplexAggregates, FiveNumberSummaryNormal) {
    std::string result = query_text(
        db_, "SELECT stat_five_number_summary(val) FROM data");
    EXPECT_FALSE(result.empty());

    double min_val = json_double(db_, result, "$.min");
    double q1 = json_double(db_, result, "$.q1");
    double q2 = json_double(db_, result, "$.median");
    double q3 = json_double(db_, result, "$.q3");
    double max_val = json_double(db_, result, "$.max");

    EXPECT_NEAR(min_val, 1.0, 1e-4);
    EXPECT_NEAR(q1, 3.25, 1e-4);
    EXPECT_NEAR(q2, 5.5, 1e-4);
    EXPECT_NEAR(q3, 7.75, 1e-4);
    EXPECT_NEAR(max_val, 10.0, 1e-4);
}

/// @brief Empty table -> NULL
TEST_F(ComplexAggregates, FiveNumberSummaryEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_five_number_summary(val) FROM empty_data"));
}

// =====================================================================
// 3. stat_frequency_table (returns JSON)
// =====================================================================

/// @brief Normal case: the frequency table is a non-empty JSON string
TEST_F(ComplexAggregates, FrequencyTableNormal) {
    std::string result = query_text(
        db_, "SELECT stat_frequency_table(val) FROM data2");
    EXPECT_FALSE(result.empty());
}

/// @brief Empty table -> NULL
TEST_F(ComplexAggregates, FrequencyTableEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_frequency_table(val) FROM empty_data"));
}

// =====================================================================
// 4. stat_frequency_count (returns JSON)
// =====================================================================

/// @brief Normal case: the frequency count is a non-empty JSON string
TEST_F(ComplexAggregates, FrequencyCountNormal) {
    std::string result = query_text(
        db_, "SELECT stat_frequency_count(val) FROM data2");
    EXPECT_FALSE(result.empty());
}

/// @brief Empty table -> NULL
TEST_F(ComplexAggregates, FrequencyCountEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_frequency_count(val) FROM empty_data"));
}

// =====================================================================
// 5. stat_relative_frequency (returns JSON)
// =====================================================================

/// @brief Normal case: the relative frequency is a non-empty JSON string
TEST_F(ComplexAggregates, RelativeFrequencyNormal) {
    std::string result = query_text(
        db_, "SELECT stat_relative_frequency(val) FROM data2");
    EXPECT_FALSE(result.empty());
}

/// @brief Empty table -> NULL
TEST_F(ComplexAggregates, RelativeFrequencyEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_relative_frequency(val) FROM empty_data"));
}

// =====================================================================
// 6. stat_cumulative_frequency (returns JSON)
// =====================================================================

/// @brief Normal case: the cumulative frequency is a non-empty JSON string
TEST_F(ComplexAggregates, CumulativeFrequencyNormal) {
    std::string result = query_text(
        db_, "SELECT stat_cumulative_frequency(val) FROM data2");
    EXPECT_FALSE(result.empty());
}

/// @brief Empty table -> NULL
TEST_F(ComplexAggregates, CumulativeFrequencyEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_cumulative_frequency(val) FROM empty_data"));
}

// =====================================================================
// 7. stat_cumulative_relative_frequency (returns JSON)
// =====================================================================

/// @brief Normal case: the cumulative relative frequency is a non-empty JSON string
TEST_F(ComplexAggregates, CumulativeRelativeFrequencyNormal) {
    std::string result = query_text(
        db_, "SELECT stat_cumulative_relative_frequency(val) FROM data2");
    EXPECT_FALSE(result.empty());
}

/// @brief Empty table -> NULL
TEST_F(ComplexAggregates, CumulativeRelativeFrequencyEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_cumulative_relative_frequency(val) FROM empty_data"));
}

// =====================================================================
// 8. stat_t_test2 (returns JSON)
// =====================================================================

/// @brief Normal case: the two groups differ clearly, so p_value < 0.05
TEST_F(ComplexAggregates, TTest2Normal) {
    std::string result = query_text(
        db_, "SELECT stat_t_test2(val, grp) FROM grp_data");
    EXPECT_FALSE(result.empty());

    double p_value = json_double(db_, result, "$.p_value");
    EXPECT_LT(p_value, 0.05);
}

/// @brief Empty table -> NULL
TEST_F(ComplexAggregates, TTest2Empty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_t_test2(val, val) FROM empty_data"));
}

// =====================================================================
// 9. stat_t_test_welch (returns JSON)
// =====================================================================

/// @brief Normal case: p_value < 0.05 for the Welch t-test as well
TEST_F(ComplexAggregates, TTestWelchNormal) {
    std::string result = query_text(
        db_, "SELECT stat_t_test_welch(val, grp) FROM grp_data");
    EXPECT_FALSE(result.empty());

    double p_value = json_double(db_, result, "$.p_value");
    EXPECT_LT(p_value, 0.05);
}

/// @brief Empty table -> NULL
TEST_F(ComplexAggregates, TTestWelchEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_t_test_welch(val, val) FROM empty_data"));
}

// =====================================================================
// 10. stat_f_test (returns JSON)
// =====================================================================

/// @brief Normal case: the F-test result is a non-empty JSON string
TEST_F(ComplexAggregates, FTestNormal) {
    std::string result = query_text(
        db_, "SELECT stat_f_test(val, grp) FROM grp_data");
    EXPECT_FALSE(result.empty());

    double p_value = json_double(db_, result, "$.p_value");
    EXPECT_TRUE(std::isfinite(p_value));
}

/// @brief Empty table -> NULL
TEST_F(ComplexAggregates, FTestEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_f_test(val, val) FROM empty_data"));
}

// =====================================================================
// 11. stat_mann_whitney (returns JSON)
// =====================================================================

/// @brief Normal case: the two groups differ clearly, so p_value < 0.05
TEST_F(ComplexAggregates, MannWhitneyNormal) {
    std::string result = query_text(
        db_, "SELECT stat_mann_whitney(val, grp) FROM grp_data");
    EXPECT_FALSE(result.empty());

    double p_value = json_double(db_, result, "$.p_value");
    EXPECT_LT(p_value, 0.05);
}

/// @brief Empty table -> NULL
TEST_F(ComplexAggregates, MannWhitneyEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_mann_whitney(val, val) FROM empty_data"));
}

// =====================================================================
// 12. stat_chisq_independence (returns JSON)
// =====================================================================

/// @brief Normal case: the chi-square test of independence is a non-empty JSON string
TEST_F(ComplexAggregates, ChisqIndependenceNormal) {
    std::string result = query_text(
        db_, "SELECT stat_chisq_independence(val, grp) FROM grp_data");
    EXPECT_FALSE(result.empty());
}

/// @brief Empty table -> NULL
TEST_F(ComplexAggregates, ChisqIndependenceEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_chisq_independence(val, val) FROM empty_data"));
}

// =====================================================================
// 13. stat_anova1 (returns JSON)
// =====================================================================

/// @brief Normal case: one-way ANOVA; the two groups differ clearly, so p_value < 0.05
TEST_F(ComplexAggregates, Anova1Normal) {
    std::string result = query_text(
        db_, "SELECT stat_anova1(val, grp) FROM grp_data");
    EXPECT_FALSE(result.empty());

    double f_stat = json_double(db_, result, "$.f_statistic");
    double p_value = json_double(db_, result, "$.p_value");
    double df_between = json_double(db_, result, "$.df_between");
    double df_within = json_double(db_, result, "$.df_within");

    EXPECT_TRUE(std::isfinite(f_stat));
    EXPECT_LT(p_value, 0.05);
    EXPECT_TRUE(std::isfinite(df_between));
    EXPECT_TRUE(std::isfinite(df_within));
}

/// @brief Empty table -> NULL
TEST_F(ComplexAggregates, Anova1Empty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_anova1(val, val) FROM empty_data"));
}

// =====================================================================
// 14. stat_contingency_table (returns JSON)
// =====================================================================

/// @brief Normal case: the contingency table is a non-empty JSON string
TEST_F(ComplexAggregates, ContingencyTableNormal) {
    std::string result = query_text(
        db_, "SELECT stat_contingency_table(val, grp) FROM grp_data");
    EXPECT_FALSE(result.empty());
}

/// @brief Empty table -> NULL
TEST_F(ComplexAggregates, ContingencyTableEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_contingency_table(val, val) FROM empty_data"));
}

// =====================================================================
// 15. stat_cohens_d2 (returns REAL)
// =====================================================================

/// @brief Normal case: Cohen's d for two groups (measured value ~ 4.304)
TEST_F(ComplexAggregates, CohensD2Normal) {
    double result = query_double(
        db_, "SELECT stat_cohens_d2(val, grp) FROM grp_data");
    EXPECT_TRUE(std::isfinite(result));
    EXPECT_NEAR(result, 4.304, 0.1);
}

/// @brief Empty table -> NULL
TEST_F(ComplexAggregates, CohensD2Empty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_cohens_d2(val, val) FROM empty_data"));
}

// =====================================================================
// 16. stat_hedges_g2 (returns REAL)
// =====================================================================

/// @brief Normal case: close to Cohen's d
TEST_F(ComplexAggregates, HedgesG2Normal) {
    double result = query_double(
        db_, "SELECT stat_hedges_g2(val, grp) FROM grp_data");
    EXPECT_TRUE(std::isfinite(result));
    EXPECT_GT(result, 0.0);

    // Compared with Cohen's d, smaller by the correction factor
    double cohens_d = query_double(
        db_, "SELECT stat_cohens_d2(val, grp) FROM grp_data");
    EXPECT_NEAR(result, cohens_d, 0.5);
}

/// @brief Empty table -> NULL
TEST_F(ComplexAggregates, HedgesG2Empty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_hedges_g2(val, val) FROM empty_data"));
}

// =====================================================================
// 17. stat_glass_delta (returns REAL)
// =====================================================================

/// @brief Normal case: Glass's delta (sign depends on the reference group, measured ~ -3.055)
TEST_F(ComplexAggregates, GlassDeltaNormal) {
    double result = query_double(
        db_, "SELECT stat_glass_delta(val, grp) FROM grp_data");
    EXPECT_TRUE(std::isfinite(result));
    EXPECT_NEAR(result, -3.055, 0.1);
}

/// @brief Empty table -> NULL
TEST_F(ComplexAggregates, GlassDeltaEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_glass_delta(val, val) FROM empty_data"));
}

// =====================================================================
// 18. stat_ci_mean_diff (returns JSON)
// =====================================================================

/// @brief Normal case: the groups clearly differ, so lower > 0 and upper > 0
TEST_F(ComplexAggregates, CiMeanDiffNormal) {
    std::string result = query_text(
        db_, "SELECT stat_ci_mean_diff(val, grp) FROM grp_data");
    EXPECT_FALSE(result.empty());

    double lower = json_double(db_, result, "$.lower");
    double upper = json_double(db_, result, "$.upper");
    EXPECT_GT(lower, 0.0);
    EXPECT_GT(upper, 0.0);
}

/// @brief Empty table -> NULL
TEST_F(ComplexAggregates, CiMeanDiffEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_ci_mean_diff(val, val) FROM empty_data"));
}

// =====================================================================
// 19. stat_ci_mean_diff_welch (returns JSON)
// =====================================================================

/// @brief Normal case: lower > 0 and upper > 0 for the Welch form too
TEST_F(ComplexAggregates, CiMeanDiffWelchNormal) {
    std::string result = query_text(
        db_, "SELECT stat_ci_mean_diff_welch(val, grp) FROM grp_data");
    EXPECT_FALSE(result.empty());

    double lower = json_double(db_, result, "$.lower");
    double upper = json_double(db_, result, "$.upper");
    EXPECT_GT(lower, 0.0);
    EXPECT_GT(upper, 0.0);
}

/// @brief Empty table -> NULL
TEST_F(ComplexAggregates, CiMeanDiffWelchEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_ci_mean_diff_welch(val, val) FROM empty_data"));
}

// =====================================================================
// 20. stat_kaplan_meier (returns JSON)
// =====================================================================

/// @brief Normal case: the Kaplan-Meier estimate is a non-empty JSON string
TEST_F(ComplexAggregates, KaplanMeierNormal) {
    std::string result = query_text(
        db_, "SELECT stat_kaplan_meier(time, event) FROM surv_data");
    EXPECT_FALSE(result.empty());
}

/// @brief Empty table -> NULL
TEST_F(ComplexAggregates, KaplanMeierEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_kaplan_meier(val, val) FROM empty_data"));
}

// =====================================================================
// 21. stat_nelson_aalen (returns JSON)
// =====================================================================

/// @brief Normal case: the Nelson-Aalen estimate is a non-empty JSON string
TEST_F(ComplexAggregates, NelsonAalenNormal) {
    std::string result = query_text(
        db_, "SELECT stat_nelson_aalen(time, event) FROM surv_data");
    EXPECT_FALSE(result.empty());
}

/// @brief Empty table -> NULL
TEST_F(ComplexAggregates, NelsonAalenEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_nelson_aalen(val, val) FROM empty_data"));
}

// =====================================================================
// 22. stat_logrank (returns JSON)
// =====================================================================

/// @brief Normal case: the log-rank test result is a non-empty JSON string
TEST_F(ComplexAggregates, LograrkNormal) {
    std::string result = query_text(
        db_, "SELECT stat_logrank(time, event, grp) FROM surv2");
    EXPECT_FALSE(result.empty());

    double statistic = json_double(db_, result, "$.statistic");
    double p_value = json_double(db_, result, "$.p_value");
    EXPECT_TRUE(std::isfinite(statistic));
    EXPECT_TRUE(std::isfinite(p_value));
}

/// @brief Empty table -> NULL
TEST_F(ComplexAggregates, LograrkEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_logrank(val, val, val) FROM empty_data"));
}

// =====================================================================
// 23. stat_bootstrap (returns JSON, non-deterministic)
// =====================================================================

/// @brief Normal case: bootstrap estimate ~ 5.5 (+/-2.0)
TEST_F(ComplexAggregates, BootstrapNormal) {
    std::string result = query_text(
        db_, "SELECT stat_bootstrap(val, 500) FROM data");
    EXPECT_FALSE(result.empty());

    double estimate = json_double(db_, result, "$.estimate");
    double se = json_double(db_, result, "$.standard_error");
    EXPECT_TRUE(std::isfinite(estimate));
    EXPECT_TRUE(std::isfinite(se));
    EXPECT_NEAR(estimate, 5.5, 2.0);
}

/// @brief Empty table -> NULL
TEST_F(ComplexAggregates, BootstrapEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_bootstrap(val, 500) FROM empty_data"));
}

// =====================================================================
// 24. stat_bootstrap_bca (returns JSON, non-deterministic)
// =====================================================================

/// @brief Normal case: the BCa bootstrap estimate is a non-empty JSON string
TEST_F(ComplexAggregates, BootstrapBcaNormal) {
    std::string result = query_text(
        db_, "SELECT stat_bootstrap_bca(val, 500) FROM data");
    EXPECT_FALSE(result.empty());
}

/// @brief Empty table -> NULL
TEST_F(ComplexAggregates, BootstrapBcaEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_bootstrap_bca(val, 500) FROM empty_data"));
}

// =====================================================================
// 25. stat_bootstrap_sample (returns JSON, non-deterministic)
// =====================================================================

/// @brief Normal case: the bootstrap sample is a non-empty JSON array
TEST_F(ComplexAggregates, BootstrapSampleNormal) {
    std::string result = query_text(
        db_, "SELECT stat_bootstrap_sample(val) FROM data");
    EXPECT_FALSE(result.empty());
}

/// @brief Empty table -> NULL
TEST_F(ComplexAggregates, BootstrapSampleEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_bootstrap_sample(val) FROM empty_data"));
}

// =====================================================================
// 26. stat_permutation_test2 (returns JSON, non-deterministic)
// =====================================================================

/// @brief Normal case: permutation test; the groups differ clearly, so p_value < 0.1
TEST_F(ComplexAggregates, PermutationTest2Normal) {
    std::string result = query_text(
        db_, "SELECT stat_permutation_test2(val, grp) FROM grp_data");
    EXPECT_FALSE(result.empty());

    double statistic = json_double(db_, result, "$.observed_statistic");
    double p_value = json_double(db_, result, "$.p_value");
    EXPECT_TRUE(std::isfinite(statistic));
    EXPECT_TRUE(std::isfinite(p_value));
    EXPECT_LT(p_value, 0.1);
}

/// @brief Empty table -> NULL
TEST_F(ComplexAggregates, PermutationTest2Empty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_permutation_test2(val, val) FROM empty_data"));
}

// =====================================================================
// 27. stat_permutation_paired (returns JSON, non-deterministic)
// =====================================================================

/// @brief Normal case: the paired permutation test is a non-empty JSON string
TEST_F(ComplexAggregates, PermutationPairedNormal) {
    std::string result = query_text(
        db_, "SELECT stat_permutation_paired(x, y) FROM xy_data");
    EXPECT_FALSE(result.empty());
}

/// @brief Empty table -> NULL
TEST_F(ComplexAggregates, PermutationPairedEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_permutation_paired(val, val) FROM empty_data"));
}

// =====================================================================
// 28. stat_permutation_corr (returns JSON, non-deterministic)
// =====================================================================

/// @brief Normal case: the correlation permutation test is a non-empty JSON string
TEST_F(ComplexAggregates, PermutationCorrNormal) {
    std::string result = query_text(
        db_, "SELECT stat_permutation_corr(x, y) FROM xy_data");
    EXPECT_FALSE(result.empty());
}

/// @brief Empty table -> NULL
TEST_F(ComplexAggregates, PermutationCorrEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_permutation_corr(val, val) FROM empty_data"));
}

// =====================================================================
// 29. stat_acf (returns JSON)
// =====================================================================

/// @brief Normal case: the autocorrelation function is a non-empty JSON array
TEST_F(ComplexAggregates, AcfNormal) {
    std::string result = query_text(
        db_, "SELECT stat_acf(val, 5) FROM data");
    EXPECT_FALSE(result.empty());
}

/// @brief Empty table -> NULL
TEST_F(ComplexAggregates, AcfEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_acf(val, 5) FROM empty_data"));
}

// =====================================================================
// 30. stat_pacf (returns JSON)
// =====================================================================

/// @brief Normal case: the partial autocorrelation function is a non-empty JSON array
TEST_F(ComplexAggregates, PacfNormal) {
    std::string result = query_text(
        db_, "SELECT stat_pacf(val, 5) FROM data");
    EXPECT_FALSE(result.empty());
}

/// @brief Empty table -> NULL
TEST_F(ComplexAggregates, PacfEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_pacf(val, 5) FROM empty_data"));
}

// =====================================================================
// 31. stat_sample_replace (returns JSON, non-deterministic)
// =====================================================================

/// @brief Normal case: sampling with replacement gives a non-empty JSON array
TEST_F(ComplexAggregates, SampleReplaceNormal) {
    std::string result = query_text(
        db_, "SELECT stat_sample_replace(val, 3) FROM data");
    EXPECT_FALSE(result.empty());
}

/// @brief Empty table -> NULL
TEST_F(ComplexAggregates, SampleReplaceEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_sample_replace(val, 3) FROM empty_data"));
}

// =====================================================================
// 32. stat_sample (returns JSON, non-deterministic)
// =====================================================================

/// @brief Normal case: sampling without replacement gives a non-empty JSON array
TEST_F(ComplexAggregates, SampleNormal) {
    std::string result = query_text(
        db_, "SELECT stat_sample(val, 3) FROM data");
    EXPECT_FALSE(result.empty());
}

/// @brief Empty table -> NULL
TEST_F(ComplexAggregates, SampleEmpty) {
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_sample(val, 3) FROM empty_data"));
}

// =====================================================================
// 33-41. Group-column form (value, group)
//
// Tests and post-hoc tests taking the same "values + groups" form as stat_anova1.
// Expected values are measured from R 4.4.2.
//   v <- c(10,12,14,11,13, 20,30,15,25,40, 15,17,16,18,14)
//   g <- factor(rep(1:3, each = 5))
// =====================================================================

/// @brief Create the group test data (three groups, unequal variances)
static void create_group_table(sqlite3* db) {
    exec_sql(db, "CREATE TABLE g3(val REAL, grp INT)");
    exec_sql(db,
        "INSERT INTO g3 VALUES "
        "(10,1),(12,1),(14,1),(11,1),(13,1),"
        "(20,2),(30,2),(15,2),(25,2),(40,2),"
        "(15,3),(17,3),(16,3),(18,3),(14,3)");
}

/// @brief Create the group test data (three groups, equal variances, for post-hoc tests)
static void create_balanced_group_table(sqlite3* db) {
    exec_sql(db, "CREATE TABLE gb(val REAL, grp INT)");
    exec_sql(db,
        "INSERT INTO gb VALUES "
        "(10,1),(12,1),(14,1),(11,1),(13,1),"
        "(20,2),(22,2),(19,2),(21,2),(23,2),"
        "(15,3),(17,3),(16,3),(18,3),(14,3)");
}

/// @brief Normal case: Kruskal-Wallis matches R's kruskal.test()
TEST_F(ComplexAggregates, KruskalWallisMatchesR) {
    create_group_table(db_);
    std::string r = query_text(db_, "SELECT stat_kruskal_wallis(val, grp) FROM g3");
    ASSERT_FALSE(r.empty());
    EXPECT_NEAR(json_double(db_, r, "$.statistic"), 10.75341, 1e-4);
    EXPECT_NEAR(json_double(db_, r, "$.p_value"), 0.004623041, 1e-8);
    EXPECT_NEAR(json_double(db_, r, "$.df"), 2.0, 1e-9);
}

/// @brief Normal case: Levene matches R's car::leveneTest()
///        (statcpp uses the median-based Brown-Forsythe form, as car does by default)
TEST_F(ComplexAggregates, LeveneMatchesR) {
    create_group_table(db_);
    std::string r = query_text(db_, "SELECT stat_levene(val, grp) FROM g3");
    ASSERT_FALSE(r.empty());
    EXPECT_NEAR(json_double(db_, r, "$.statistic"), 4.961652, 1e-5);
    EXPECT_NEAR(json_double(db_, r, "$.p_value"), 0.02689376, 1e-7);
}

/// @brief Normal case: Bartlett matches R's bartlett.test()
TEST_F(ComplexAggregates, BartlettMatchesR) {
    create_group_table(db_);
    std::string r = query_text(db_, "SELECT stat_bartlett(val, grp) FROM g3");
    ASSERT_FALSE(r.empty());
    EXPECT_NEAR(json_double(db_, r, "$.statistic"), 14.70215, 1e-4);
    EXPECT_NEAR(json_double(db_, r, "$.p_value"), 0.0006419024, 1e-9);
}

/// @brief Boundary: with equal variances across groups, Levene and Bartlett give F=0, p=1
TEST_F(ComplexAggregates, EqualVarianceGivesZeroStatistic) {
    create_balanced_group_table(db_);
    for (const char* fn : {"stat_levene", "stat_bartlett"}) {
        std::string sql = "SELECT ";
        sql += fn;
        sql += "(val, grp) FROM gb";
        std::string r = query_text(db_, sql.c_str());
        ASSERT_FALSE(r.empty()) << fn;
        EXPECT_NEAR(json_double(db_, r, "$.statistic"), 0.0, 1e-9) << fn;
        EXPECT_NEAR(json_double(db_, r, "$.p_value"), 1.0, 1e-9) << fn;
    }
}

/// @brief Boundary: when the absolute deviations do not vary within any group but their group
///        means differ, Levene's F is +Inf (written as JSON null) with p = 0. Before statcpp 0.8.0
///        it was F = 0, p = 1. R's car::leveneTest() is not used as the reference here: it
///        reports F = 1 for such degenerate data
TEST_F(ComplexAggregates, LeveneWithoutWithinGroupSpread) {
    exec_sql(db_, "CREATE TABLE lv (val REAL, grp INTEGER)");
    exec_sql(db_, "INSERT INTO lv VALUES (1,0),(3,0),(10,1),(30,1),(5,2),(6,2)");
    std::string r = query_text(db_, "SELECT stat_levene(val, grp) FROM lv");
    ASSERT_FALSE(r.empty());
    std::string type_sql = "SELECT json_type('" + r + "', '$.statistic')";
    EXPECT_EQ(query_text(db_, type_sql.c_str()), "null");
    EXPECT_DOUBLE_EQ(json_double(db_, r, "$.p_value"), 0.0);
}

/// @brief Normal case: Cohen's f matches R's sqrt(eta2/(1-eta2))
TEST_F(ComplexAggregates, CohensFMatchesR) {
    create_group_table(db_);
    double f = query_double(db_, "SELECT stat_cohens_f(val, grp) FROM g3");
    EXPECT_NEAR(f, 1.154701, 1e-6);
}

/// @brief Normal case: Tukey HSD matches R's TukeyHSD()
///        statcpp reports group1 - group2 with group1 the lower index, whereas R
///        reports the opposite direction, so the mean difference and interval are negated
TEST_F(ComplexAggregates, TukeyHsdMatchesR) {
    create_balanced_group_table(db_);
    std::string r = query_text(db_, "SELECT stat_tukey_hsd(val, grp) FROM gb");
    ASSERT_FALSE(r.empty());
    EXPECT_NEAR(json_double(db_, r, "$.alpha"), 0.05, 1e-9);
    EXPECT_NEAR(json_double(db_, r, "$.mse"), 2.5, 1e-9);
    EXPECT_NEAR(json_double(db_, r, "$.df_error"), 12.0, 1e-9);
    // R: 2-1 diff=9, lwr=6.332136, upr=11.667864, p adj=0.0000031
    EXPECT_NEAR(json_double(db_, r, "$.comparisons[0].mean_diff"), -9.0, 1e-9);
    EXPECT_NEAR(json_double(db_, r, "$.comparisons[0].lower"), -11.667864, 1e-5);
    EXPECT_NEAR(json_double(db_, r, "$.comparisons[0].upper"), -6.332136, 1e-5);
    EXPECT_NEAR(json_double(db_, r, "$.comparisons[0].p_value"), 3.07581e-06, 1e-10);
    // R: 3-2 diff=-5, p adj=0.0008342 -> by index this is group1=1, group2=2 with +5
    EXPECT_NEAR(json_double(db_, r, "$.comparisons[2].mean_diff"), 5.0, 1e-9);
    EXPECT_NEAR(json_double(db_, r, "$.comparisons[2].p_value"), 0.00083421, 1e-8);
}

/// @brief Normal case: three groups means all pairs, so comparisons has 3 entries
TEST_F(ComplexAggregates, PosthocComparisonCount) {
    create_balanced_group_table(db_);
    for (const char* fn : {"stat_tukey_hsd", "stat_bonferroni_posthoc",
                           "stat_scheffe_posthoc"}) {
        std::string sql = "SELECT json_array_length(";
        sql += fn;
        sql += "(val, grp), '$.comparisons') FROM gb";
        EXPECT_NEAR(query_double(db_, sql.c_str()), 3.0, 1e-9) << fn;
    }
    // Dunnett compares against the control only, so k-1 = 2 entries
    EXPECT_NEAR(query_double(db_,
        "SELECT json_array_length(stat_dunnett_posthoc(val, grp), "
        "'$.comparisons') FROM gb"), 2.0, 1e-9);
}

/// @brief Normal case: alpha defaults to 0.05, or takes the value given
TEST_F(ComplexAggregates, PosthocAlphaIsConfigurable) {
    create_balanced_group_table(db_);
    EXPECT_NEAR(query_double(db_,
        "SELECT json_extract(stat_tukey_hsd(val, grp), '$.alpha') FROM gb"),
        0.05, 1e-9);
    EXPECT_NEAR(query_double(db_,
        "SELECT json_extract(stat_tukey_hsd(val, grp, 0.01), '$.alpha') FROM gb"),
        0.01, 1e-9);
}

/// @brief Normal case: Scheffe is more conservative than Tukey, so its p-value is larger
TEST_F(ComplexAggregates, ScheffeIsMoreConservativeThanTukey) {
    create_balanced_group_table(db_);
    double tukey = query_double(db_,
        "SELECT json_extract(stat_tukey_hsd(val, grp), "
        "'$.comparisons[1].p_value') FROM gb");
    double scheffe = query_double(db_,
        "SELECT json_extract(stat_scheffe_posthoc(val, grp), "
        "'$.comparisons[1].p_value') FROM gb");
    EXPECT_GT(scheffe, tukey);
}

/// @brief Error case: returns NULL when there is only one group
TEST_F(ComplexAggregates, GroupFunctionsRequireTwoGroups) {
    exec_sql(db_, "CREATE TABLE g1(val REAL, grp INT)");
    exec_sql(db_, "INSERT INTO g1 VALUES (1,1),(2,1),(3,1)");
    for (const char* fn : {"stat_kruskal_wallis", "stat_levene", "stat_bartlett",
                           "stat_cohens_f", "stat_tukey_hsd",
                           "stat_bonferroni_posthoc", "stat_scheffe_posthoc",
                           "stat_dunnett_posthoc"}) {
        std::string sql = "SELECT ";
        sql += fn;
        sql += "(val, grp) FROM g1";
        EXPECT_TRUE(query_is_null(db_, sql.c_str())) << fn;
    }
}

/// @brief Error case: empty table -> NULL
TEST_F(ComplexAggregates, GroupFunctionsEmpty) {
    for (const char* fn : {"stat_kruskal_wallis", "stat_levene", "stat_bartlett",
                           "stat_cohens_f", "stat_tukey_hsd",
                           "stat_stratified_sample"}) {
        std::string sql = "SELECT ";
        sql += fn;
        sql += "(val, val) FROM empty_data";
        EXPECT_TRUE(query_is_null(db_, sql.c_str())) << fn;
    }
}

/// @brief Error case: returns NULL when the control index exceeds the group count
TEST_F(ComplexAggregates, DunnettRejectsOutOfRangeControl) {
    create_balanced_group_table(db_);
    EXPECT_TRUE(query_is_null(
        db_, "SELECT stat_dunnett_posthoc(val, grp, 9, 0.05) FROM gb"));
}

/// @brief Error case: NULL rows are excluded when splitting into groups
TEST_F(ComplexAggregates, GroupFunctionsSkipNulls) {
    exec_sql(db_, "CREATE TABLE gn(val REAL, grp INT)");
    exec_sql(db_, "INSERT INTO gn VALUES "
                  "(10,1),(NULL,1),(12,1),(14,1),(20,2),(22,2),(NULL,2),(19,2)");
    std::string r = query_text(db_, "SELECT stat_bartlett(val, grp) FROM gn");
    ASSERT_FALSE(r.empty());
    // Only the 3 non-NULL values per group are tested, so df = k - 1 = 1
    EXPECT_NEAR(json_double(db_, r, "$.df"), 1.0, 1e-9);
}

/// @brief Normal case: stratified sampling draws from each stratum in proportion to the ratio
TEST_F(ComplexAggregates, StratifiedSampleRespectsRatio) {
    create_balanced_group_table(db_);
    // 5 rows per group across 3 groups; a ratio of 0.4 gives 2 per group = 6 in total
    double n = query_double(db_,
        "SELECT json_array_length(stat_stratified_sample(val, grp, 0.4)) FROM gb");
    EXPECT_NEAR(n, 6.0, 1e-9);
}

/// @brief Boundary: a ratio of 1.0 returns every row
TEST_F(ComplexAggregates, StratifiedSampleFullRatio) {
    create_balanced_group_table(db_);
    double n = query_double(db_,
        "SELECT json_array_length(stat_stratified_sample(val, grp, 1.0)) FROM gb");
    EXPECT_NEAR(n, 15.0, 1e-9);
}

/// @brief Normal case: Dunnett accepts the 2, 3 and 4 argument forms
///        (trailing parameters can be dropped from the right)
TEST_F(ComplexAggregates, DunnettAcceptsAllArities) {
    create_balanced_group_table(db_);
    const char* sqls[] = {
        "SELECT json_extract(stat_dunnett_posthoc(val, grp), '$.alpha') FROM gb",
        "SELECT json_extract(stat_dunnett_posthoc(val, grp, 1), '$.alpha') FROM gb",
        "SELECT json_extract(stat_dunnett_posthoc(val, grp, 1, 0.01), '$.alpha') "
        "FROM gb",
    };
    EXPECT_NEAR(query_double(db_, sqls[0]), 0.05, 1e-9);
    EXPECT_NEAR(query_double(db_, sqls[1]), 0.05, 1e-9);
    EXPECT_NEAR(query_double(db_, sqls[2]), 0.01, 1e-9);
}

// =====================================================================
// Text labels in label columns
//
// Before text labels were supported, a label column was read with
// sqlite3_value_double(), so every text label became 0.0: the group functions
// returned NULL, stat_contingency_table returned a 1x1 table and
// stat_chisq_independence raised an error.
// =====================================================================

/// @brief Create three groups labelled both by number (1, 2, 3) and by text
///        ('ctl', 'drugA', 'drugB'), so that both label orders agree
static void create_text_label_table(sqlite3* db) {
    exec_sql(db, "CREATE TABLE gl(val REAL, num INT, txt TEXT)");
    exec_sql(db,
        "INSERT INTO gl VALUES "
        "(10,1,'ctl'),(12,1,'ctl'),(14,1,'ctl'),(11,1,'ctl'),(13,1,'ctl'),"
        "(20,2,'drugA'),(30,2,'drugA'),(15,2,'drugA'),(25,2,'drugA'),(40,2,'drugA'),"
        "(15,3,'drugB'),(17,3,'drugB'),(16,3,'drugB'),(18,3,'drugB'),(14,3,'drugB')");
}

/// @brief Normal case: every group-column function gives the same result for
///        text labels as for the equivalent numeric labels (and not NULL)
TEST_F(ComplexAggregates, GroupFunctionsAcceptTextLabels) {
    create_text_label_table(db_);
    // {function, trailing arguments after the group column}
    const std::pair<const char*, const char*> calls[] = {
        {"stat_anova1", ""},
        {"stat_kruskal_wallis", ""},
        {"stat_levene", ""},
        {"stat_bartlett", ""},
        {"stat_cohens_f", ""},
        {"stat_tukey_hsd", ", 0.05"},
        {"stat_bonferroni_posthoc", ", 0.05"},
        {"stat_scheffe_posthoc", ", 0.05"},
        {"stat_dunnett_posthoc", ", 0, 0.05"},
    };
    for (const auto& call : calls) {
        const std::string by_text = std::string(call.first) + "(val, txt" + call.second + ")";
        const std::string by_num = std::string(call.first) + "(val, num" + call.second + ")";
        const std::string is_null_sql = "SELECT " + by_text + " FROM gl";
        EXPECT_FALSE(query_is_null(db_, is_null_sql.c_str())) << by_text;
        const std::string same_sql = "SELECT " + by_text + " = " + by_num + " FROM gl";
        EXPECT_EQ(query_int(db_, same_sql.c_str()), 1) << by_text;
    }
}

/// @brief Normal case: text labels are numbered in ascending order, not in the
///        order the rows arrive, so the Dunnett control index 0 is the smallest label
TEST_F(ComplexAggregates, TextLabelsAreOrderedAscending) {
    exec_sql(db_, "CREATE TABLE gord(val REAL, txt TEXT, num INT)");
    // Rows of 'b' come first; 'a' must still be group 0
    exec_sql(db_,
        "INSERT INTO gord VALUES "
        "(20,'b',2),(30,'b',2),(15,'b',2),(25,'b',2),"
        "(10,'a',1),(12,'a',1),(14,'a',1),(11,'a',1),"
        "(15,'c',3),(17,'c',3),(16,'c',3),(18,'c',3)");
    EXPECT_EQ(query_int(db_,
        "SELECT stat_dunnett_posthoc(val, txt, 0) = stat_dunnett_posthoc(val, num, 0) FROM gord"), 1);
    EXPECT_EQ(query_int(db_,
        "SELECT stat_tukey_hsd(val, txt) = stat_tukey_hsd(val, num) FROM gord"), 1);
}

/// @brief Edge case: mixed labels follow SQLite's order: numbers (compared as numbers,
///        so 2 < 10) come before text
TEST_F(ComplexAggregates, MixedLabelsFollowSqliteOrder) {
    exec_sql(db_, "CREATE TABLE gmix(val REAL, lbl, num INT)");
    exec_sql(db_,
        "INSERT INTO gmix VALUES "
        "(10,2,1),(12,2,1),(14,2,1),(11,2,1),"
        "(20,10,2),(30,10,2),(15,10,2),(25,10,2),"
        "(15,'x',3),(17,'x',3),(16,'x',3),(18,'x',3)");
    EXPECT_EQ(query_int(db_,
        "SELECT stat_dunnett_posthoc(val, lbl, 0) = stat_dunnett_posthoc(val, num, 0) FROM gmix"), 1);
}

/// @brief Edge case: blob labels are accepted as well (they sort after text)
TEST_F(ComplexAggregates, BlobLabelsAreAccepted) {
    create_text_label_table(db_);
    EXPECT_EQ(query_int(db_,
        "SELECT stat_anova1(val, CAST(txt AS BLOB)) = stat_anova1(val, num) FROM gl"), 1);
}

/// @brief Error case: rows whose text label is NULL are skipped
TEST_F(ComplexAggregates, TextLabelsSkipNulls) {
    create_text_label_table(db_);
    const std::string before = query_text(db_, "SELECT stat_anova1(val, txt) FROM gl");
    exec_sql(db_, "INSERT INTO gl VALUES (999, 1, NULL)");
    EXPECT_EQ(query_text(db_, "SELECT stat_anova1(val, txt) FROM gl"), before);
}

/// @brief Error case: a single text label is one group, so the result is NULL
TEST_F(ComplexAggregates, SingleTextLabelIsOneGroup) {
    create_text_label_table(db_);
    EXPECT_TRUE(query_is_null(db_, "SELECT stat_anova1(val, 'same') FROM gl"));
}

/// @brief Normal case: stratified sampling draws from each text-labelled stratum
TEST_F(ComplexAggregates, StratifiedSampleTextLabels) {
    create_text_label_table(db_);
    EXPECT_NEAR(query_double(db_,
        "SELECT json_array_length(stat_stratified_sample(val, txt, 1.0)) FROM gl"), 15.0, 1e-9);
    // 5 rows per stratum; a ratio of 0.4 gives 2 per stratum = 6 in total
    EXPECT_NEAR(query_double(db_,
        "SELECT json_array_length(stat_stratified_sample(val, txt, 0.4)) FROM gl"), 6.0, 1e-9);
}

/// @brief Create a 2x2 table of text categories with numeric twins
static void create_text_category_table(sqlite3* db) {
    exec_sql(db, "CREATE TABLE cat(g TEXT, p TEXT, gn INT, pn INT)");
    exec_sql(db,
        "INSERT INTO cat VALUES "
        "('M','x',1,1),('M','x',1,1),('M','y',1,2),('F','y',2,2),"
        "('F','y',2,2),('F','x',2,1),('M','x',1,1),('F','y',2,2)");
}

/// @brief Normal case: a contingency table of text categories counts each pair
///        (it was a 1x1 table of every row before)
TEST_F(ComplexAggregates, ContingencyTableTextLabels) {
    create_text_category_table(db_);
    EXPECT_EQ(query_text(db_, "SELECT stat_contingency_table(g, p) FROM cat"),
              "{\"table\":[[3,1],[1,3]],\"total\":8}");
    EXPECT_EQ(query_int(db_,
        "SELECT stat_contingency_table(g, p) = stat_contingency_table(gn, pn) FROM cat"), 1);
}

/// @brief Normal case: the chi-squared independence test accepts text categories
///        (it raised "need at least 2 rows" before)
TEST_F(ComplexAggregates, ChisqIndependenceTextLabels) {
    create_text_category_table(db_);
    EXPECT_EQ(query_int(db_,
        "SELECT stat_chisq_independence(g, p) = stat_chisq_independence(gn, pn) FROM cat"), 1);
}

// =====================================================================
// Results changed by statcpp 0.6.0 - 0.8.0
// =====================================================================

/// @brief Error case: a constant column has no correlation, so the permutation test raises an
///        SQL error (statcpp 0.5.1 returned p = 0.000999)
TEST_F(ComplexAggregates, PermutationCorrConstantRaisesError) {
    exec_sql(db_, "CREATE TABLE pcc (x REAL, y REAL)");
    exec_sql(db_, "INSERT INTO pcc VALUES (1,5),(2,5),(3,5),(4,5)");
    std::string msg = query_error(db_, "SELECT stat_permutation_corr(x, y) FROM pcc");
    EXPECT_NE(msg.find("zero variance"), std::string::npos) << msg;
}

/// @brief Edge case: with 20 groups the studentized range quantile is accurate, so the intervals
///        and decisions match R's TukeyHSD (statcpp 0.5.1 found 0 significant pairs, R finds 49)
TEST_F(ComplexAggregates, TukeyHsdManyGroups) {
    exec_sql(db_, "CREATE TABLE tk AS WITH RECURSIVE r(i) AS (SELECT 0 UNION ALL SELECT i + 1 FROM r WHERE i < 1019) "
                  "SELECT (i % 20) * 0.02 + ((i * 7919) % 101) * 0.01 AS val, i % 20 AS grp FROM r");
    exec_sql(db_, "CREATE TABLE tkr AS SELECT stat_tukey_hsd(val, grp) AS j FROM tk");
    const char* kSignificant = "\"significant\":true";
    std::string count_sql = std::string("SELECT (length(j) - length(replace(j, '") + kSignificant +
                            "', ''))) / length('" + kSignificant + "') FROM tkr";
    EXPECT_EQ(query_int(db_, count_sql.c_str()), 49);
    // Half-width of each interval = qtukey(0.95, 20, 1000) * se (R: 5.0253470111150271)
    const double half = query_double(
        db_, "SELECT (json_extract(j, '$.comparisons[0].upper') - json_extract(j, '$.comparisons[0].mean_diff'))"
             " / json_extract(j, '$.comparisons[0].se') FROM tkr");
    EXPECT_NEAR(half, 5.0253470111150271, 1e-9);
}
