#include "tests.h"
#include "../core/timestamp.h"

TEST(AnalyzerTest, StandardTest) {
    const auto result = Analyzer{}.analyze("test_data/normal_test.log");

    EXPECT_EQ(result.status, AnalysisStatus::Ok);
    EXPECT_EQ(result.total_processed, 12u);
    EXPECT_EQ(result.successful_requests, 5u);
    EXPECT_EQ(result.error_requests, 7u);
    EXPECT_EQ(result.failed_parses, 8u);
    EXPECT_EQ(result.ip.at("192.168.2.145"), 4u);
    EXPECT_EQ(result.time_distribution.at("07:00"), 1u);
    EXPECT_EQ(result.time_distribution.at("20:00"), 2u);
    EXPECT_EQ(result.error_counts.at("500"), 2u);
    EXPECT_EQ(result.error_counts.count("402"), 0u);
}

TEST(AnalyzerTest, DistinguishesFileFailures) {
    Analyzer analyzer;
    const auto empty = analyzer.analyze("test_data/empty_test.log");
    const auto missing = analyzer.analyze("test_data/nonexistent.log");
    const auto invalid = analyzer.analyze("test_data/test_single_line.txt");
    const auto directory = analyzer.analyze("test_data");

    EXPECT_EQ(empty.status, AnalysisStatus::EmptyFile);
    EXPECT_EQ(empty.total_processed, 0u);
    EXPECT_EQ(empty.failed_parses, 0u);
    EXPECT_EQ(missing.status, AnalysisStatus::FileNotFound);
    EXPECT_EQ(invalid.status, AnalysisStatus::InvalidLogs);
    EXPECT_EQ(invalid.failed_parses, 1u);
    EXPECT_EQ(directory.status, AnalysisStatus::OpenError);
}

TEST(AnalyzerTest, AppliesFiltersWhileCountingMalformedLines) {
    AnalysisOptions options;
    options.source = LogSource::Nginx;
    options.status = 404;
    options.ip = "2001:db8::1";
    options.from = ParseUtcTimestamp("2024-10-14T21:45:00Z");
    options.to = ParseUtcTimestamp("2024-10-14T22:00:00Z");
    ASSERT_TRUE(options.from.has_value());
    ASSERT_TRUE(options.to.has_value());

    const auto result = Analyzer{}.analyze("examples/access.log", options);
    EXPECT_EQ(result.status, AnalysisStatus::Ok);
    EXPECT_EQ(result.source, LogSource::Nginx);
    EXPECT_EQ(result.total_processed, 1u);
    EXPECT_EQ(result.error_requests, 1u);
    EXPECT_EQ(result.failed_parses, 1u);
    EXPECT_EQ(result.filtered_out, 4u);
    EXPECT_EQ(result.time_distribution.at("00:00"), 1u);
    EXPECT_EQ(result.format_counts.at(LogFormat::Combined), 1u);

    options.to = options.from;
    options.from.reset();
    const auto no_matches = Analyzer{}.analyze("examples/access.log", options);
    EXPECT_EQ(no_matches.status, AnalysisStatus::Ok);
    EXPECT_EQ(no_matches.total_processed, 0u);
    EXPECT_EQ(no_matches.filtered_out, 5u);
    EXPECT_EQ(no_matches.failed_parses, 1u);
}
