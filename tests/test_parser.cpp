#include "tests.h"

TEST(ParserTest, NormalTest) {
    std::string line = "192.168.1.105 - - [15/Oct/2024:14:32:01 +0300] \"GET /api/users HTTP/1.1\" 200 1234";
    Parser parser;
    LogInformation data = parser.Parse(line);
    EXPECT_EQ(data.ip, "192.168.1.105");
    EXPECT_EQ(data.time, "15/Oct/2024:14:32:01 +0300");
    EXPECT_EQ(data.operation, "GET");
    EXPECT_EQ(data.url, "/api/users");
    EXPECT_EQ(data.status, 200);
    EXPECT_EQ(data.answer_size, 1234u);
    EXPECT_TRUE(data.parse_success);
}

TEST(ParserTest, InvalidOneParametrTest) {
    std::string line = "192.168.1 - - [15/Oct/2024:14:32:01 +0300] \"GET /api/users HTTP/1.1\" 200 1234";
    Parser parser;
    LogInformation data = parser.Parse(line);
    EXPECT_FALSE(data.parse_success);
}

TEST(ParserTest, EmptyTest) {
    std::string line = "";
    Parser parser;
    LogInformation data = parser.Parse(line);
    EXPECT_FALSE(data.parse_success);
}

TEST(ParserTest, FormatAndProtocolAreIndependent) {
    Parser parser;
    for (const std::string version : {"1.0", "1.1", "2", "2.0", "3"}) {
        const auto line = "192.0.2.1 ident alice [15/Oct/2024:09:32:01 +0300] "
                          "\"GET /path?x=1 HTTP/" + version + "\" 200 0";
        auto common = parser.Parse(line);
        ASSERT_TRUE(common.parse_success) << version;
        EXPECT_EQ(common.format, LogFormat::Common);
        EXPECT_EQ(common.http_version, version);
        EXPECT_EQ(common.answer_size, 0u);

        auto combined = parser.Parse(line + R"( "-" "Example \"agent\" HTTP/1.1" 0.1 [backend info])");
        ASSERT_TRUE(combined.parse_success) << version;
        EXPECT_EQ(combined.format, LogFormat::Combined);
        EXPECT_EQ(combined.http_version, version);
    }
}

TEST(ParserTest, Ipv6MissingSizeAndAppendedFields) {
    const auto entry = Parser{}.Parse(
        "2001:db8::1 - - [1/Jan/2025:00:01:02 -0330] "
        "\"PROPFIND /resource HTTP/2\" 404 - rt=0.042 \"extra text\"\r");
    ASSERT_TRUE(entry.parse_success);
    EXPECT_EQ(entry.ip, "2001:db8::1");
    EXPECT_EQ(entry.operation, "PROPFIND");
    EXPECT_EQ(entry.url, "/resource");
    EXPECT_EQ(entry.status, 404);
    EXPECT_EQ(entry.format, LogFormat::Common);
    EXPECT_FALSE(entry.answer_size.has_value());
}

TEST(ParserTest, SupportsHostnamesAndMissingRequest) {
    const auto entry = Parser{}.Parse(
        "client.example.test - - [01/Jan/1970:03:00:00 +0300] \"-\" 408 18446744073709551615");
    ASSERT_TRUE(entry.parse_success);
    EXPECT_EQ(entry.ip, "client.example.test");
    EXPECT_EQ(entry.timestamp, 0);
    EXPECT_EQ(entry.answer_size, UINT64_MAX);
    EXPECT_TRUE(entry.operation.empty());
    EXPECT_TRUE(entry.url.empty());
    EXPECT_TRUE(entry.http_version.empty());
}

TEST(ParserTest, RejectsInvalidAndOutOfRangeNumbersWithoutThrowing) {
    const std::string prefix = "192.0.2.1 - - [15/Oct/2024:09:32:01 +0300] \"GET / HTTP/2\" ";
    for (const std::string suffix : {"999999999999999999 1234", "99 1234", "600 1234",
                                     "200 18446744073709551616", "200 12x", "200 -1",
                                     "200 - \"unterminated"}) {
        const auto entry = Parser{}.Parse(prefix + suffix);
        EXPECT_FALSE(entry.parse_success) << suffix;
        EXPECT_EQ(entry.format, LogFormat::Unknown);
        EXPECT_EQ(entry.status, 0);
        EXPECT_FALSE(entry.answer_size.has_value());
    }
}

TEST(ParserTest, RejectsMalformedAddressesAndMarkup) {
    Parser parser;
    for (const std::string address : {"192.0.2.999", "2001:::1", "host..example", "."}) {
        EXPECT_FALSE(parser.Parse(address + " - - [15/Oct/2024:09:32:01 +0300] \"GET / HTTP/2\" 200 0")
                         .parse_success) << address;
    }
    EXPECT_FALSE(parser.Parse("192.0.2.1 - - [15/Oct/2024:09:32:01 +0300] \"GET / HTTP/2\"200 0")
                     .parse_success);
    EXPECT_FALSE(parser.Parse("192.0.2.1 - - [29/Feb/2023:09:32:01 +0300] \"GET / HTTP/2\" 200 0")
                     .parse_success);
}

TEST(ParserTest, InterpretsTheLogOffsetAcrossDates) {
    const auto east = Parser{}.Parse("192.0.2.1 - - [01/Jan/1970:01:00:00 +0100] \"-\" 400 -");
    const auto west = Parser{}.Parse("192.0.2.1 - - [31/Dec/1969:20:30:00 -0330] \"-\" 400 -");
    ASSERT_TRUE(east.parse_success);
    ASSERT_TRUE(west.parse_success);
    EXPECT_EQ(east.timestamp, 0);
    EXPECT_EQ(west.timestamp, 0);
}
