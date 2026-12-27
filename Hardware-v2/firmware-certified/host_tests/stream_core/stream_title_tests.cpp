// uses-cert: stamp-file GOLD 6C3B-FD9D-6DA4-72CA
/// @file
/// A title is always short, printable UTF-8.

#include <gtest/gtest.h>

#include <string>

#include "stream/stream_title.hpp"
#include "stream_test_constants.hpp"

namespace {

using stream::StreamTitle;

// uses-cert: stamp GOLD 38CF-A08F-F7FB-9AC5
TEST(StreamTitle, KeepsAPrintableText)
{
    EXPECT_EQ(StreamTitle::fromBytes("Mina - Se telefonando").text(),
              "Mina - Se telefonando");
    EXPECT_EQ(StreamTitle::fromBytes("Citt\xc3\xa0 \xe2\x82\xac").text(),
              "Citt\xc3\xa0 \xe2\x82\xac");
    EXPECT_FALSE(StreamTitle::fromBytes("x").empty());
    EXPECT_TRUE(StreamTitle().empty());
    EXPECT_TRUE(StreamTitle::fromBytes("").empty());
}

// uses-cert: stamp GOLD 297B-5358-6AD7-7551
TEST(StreamTitle, LeavesControlCharactersOut)
{
    const std::string raw("a\r\nb\tc\x7f" "d\0e", sizeof("a\r\nb\tc_d_e") - 1);
    EXPECT_EQ(StreamTitle::fromBytes(raw).text(), "abcde");
}

// uses-cert: stamp GOLD 76C2-0959-B6A9-78C4
TEST(StreamTitle, ShowsAByteThatIsNoUtf8AsAQuestionMark)
{
    EXPECT_EQ(StreamTitle::fromBytes("Citt\xe0 nuova").text(),
              "Citt? nuova");
    EXPECT_EQ(StreamTitle::fromBytes("a\xc3").text(), "a?");
    EXPECT_EQ(StreamTitle::fromBytes("\x80z").text(), "?z");
}

// uses-cert: stamp GOLD 2F82-B9DA-844C-18C7
TEST(StreamTitle, HoldsAtMost128Bytes)
{
    const std::string longText(stream_test::kLongTitle, 'a');
    EXPECT_EQ(StreamTitle::fromBytes(longText).text(),
              std::string(stream_test::kTitleLimit, 'a'));
}

// uses-cert: stamp GOLD 4904-F0CC-D450-682F
TEST(StreamTitle, IsCutBetweenTwoCharacters)
{
    const std::string head(stream_test::kBelowTitleLimit, 'a');
    EXPECT_EQ(StreamTitle::fromBytes(head + "\xc3\xa0" + "b").text(), head);
}

// uses-cert: stamp GOLD A5CC-471E-A7BC-1744
TEST(StreamTitle, ComparesByText)
{
    EXPECT_TRUE(StreamTitle::fromBytes("a\n") == StreamTitle::fromBytes("a"));
    EXPECT_FALSE(StreamTitle::fromBytes("a") == StreamTitle::fromBytes("b"));
}

}  // namespace
