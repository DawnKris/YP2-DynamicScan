#include <gtest/gtest.h>
#include <string>
#include <string_view>

#include "scan.hpp"

using std::string;
using std::string_view;

TEST(ScanTest, SignedIntOk) {
    auto r = stdx::scan<int32_t>("x=-5", "x={%d}");
    ASSERT_TRUE(r.has_value());
    auto [v] = r->values();
    EXPECT_EQ(v, -5);
}

TEST(ScanTest, UnsignedOk) {
    auto r = stdx::scan<uint32_t>("u=5", "u={%u}");
    ASSERT_TRUE(r.has_value());
    auto [v] = r->values();
    EXPECT_EQ(v, 5u);
}

TEST(ScanTest, FloatOkDouble) {
    auto r = stdx::scan<double>("pi=3.1415", "pi={%f}");
    ASSERT_TRUE(r.has_value());
    auto [v] = r->values();
    EXPECT_NEAR(v, 3.1415, 1e-9);
}

TEST(ScanTest, StringOk) {
    auto r = stdx::scan<string>("name=Kris", "name={%s}");
    ASSERT_TRUE(r.has_value());
    auto [v] = r->values();
    EXPECT_EQ(v, "Kris");
}

TEST(ScanTest, StringViewOk) {
    auto r = stdx::scan<string_view>("k=abc", "k={%s}");
    ASSERT_TRUE(r.has_value());
    auto [v] = r->values();
    EXPECT_EQ(v, "abc");
}

TEST(ScanTest, MixedMultipleOk) {
    auto r = stdx::scan<int32_t, double>("sum 5 and 3.5", "sum {%d} and {%f}");
    ASSERT_TRUE(r.has_value());
    auto [a, b] = r->values();
    EXPECT_EQ(a, 5);
    EXPECT_NEAR(b, 3.5, 1e-9);
}

TEST(ScanTest, EmptySpecifierUsesType) {
    auto r = stdx::scan<uint16_t>("n=7", "n={}");
    ASSERT_TRUE(r.has_value());
    auto [v] = r->values();
    EXPECT_EQ(v, 7u);
}

TEST(ScanTest, MismatchSpecifierAndTypeIsError) {
    auto r = stdx::scan<string>("word=abc", "word={%d}");
    EXPECT_FALSE(r.has_value());
}

TEST(ScanTest, UnknownSpecifierIsError) {
    auto r = stdx::scan<int32_t>("n=10", "n={%x}");
    EXPECT_FALSE(r.has_value());
}

TEST(ScanTest, NotFullyNumericIsError) {
    auto r = stdx::scan<uint32_t>("n=12a", "n={%u}");
    EXPECT_FALSE(r.has_value());
}

TEST(ScanTest, PlaceholdersCountMismatchIsError) {
    auto r = stdx::scan<int32_t>("x=1 y=2", "x={} y={}");
    EXPECT_FALSE(r.has_value());
}

TEST(ScanTest, UnformattedTextMismatchIsError) {
    auto r = stdx::scan<int32_t>("value=10", "val={}");
    EXPECT_FALSE(r.has_value());
}
