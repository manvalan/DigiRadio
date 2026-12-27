// uses-cert: stamp-file GOLD 4DE0-CCD5-211C-6B1F
/// @file
/// A URL of a station is valid by construction.

#include <gtest/gtest.h>

#include <string>
#include <string_view>

#include "stream/stream_url.hpp"
#include "stream_test_constants.hpp"

namespace {

using stream::StreamUrl;
using stream::UrlError;
using stream::UrlSecurity;

// uses-cert: stamp GOLD C564-313C-DA5D-812F
std::string urlOfLength(std::size_t length)
{
    std::string url = "http://a";
    url.resize(length, 'b');
    return url;
}

// uses-cert: stamp GOLD DB41-A07C-2EDD-7121
void expectRefused(std::string_view text, UrlError reason)
{
    const auto url = StreamUrl::parse(text);
    ASSERT_FALSE(url.has_value()) << text;
    EXPECT_EQ(url.error(), reason) << text;
}

// uses-cert: stamp GOLD BDEC-C307-EA17-FBE1
void expectHost(std::string_view text, std::string_view host)
{
    const auto url = StreamUrl::parse(text);
    ASSERT_TRUE(url.has_value()) << text;
    EXPECT_EQ(url->host(), host);
    EXPECT_EQ(url->text(), text);
}

// uses-cert: stamp GOLD 082E-6C59-4125-B7D5
TEST(StreamUrl, KeepsTheTextAndGivesTheHost)
{
    expectHost("http://edge.example.net/RMC.mp3", "edge.example.net");
    expectHost("https://radio.example:8443/a?b=c", "radio.example");
    expectHost("http://10.0.0.2:8000", "10.0.0.2");
    expectHost("http://host.example?x=1", "host.example");
    expectHost("http://host.example#x", "host.example");
}

// uses-cert: stamp GOLD D9D6-65DB-A48D-C635
TEST(StreamUrl, ReadsTheSchemeWhateverItsCase)
{
    const auto plain = StreamUrl::parse("HtTp://a.example/");
    const auto tls = StreamUrl::parse("HTTPS://a.example/");
    ASSERT_TRUE(plain && tls);
    EXPECT_EQ(plain->secure(), UrlSecurity::Plain);
    EXPECT_EQ(tls->secure(), UrlSecurity::Tls);
}

// uses-cert: stamp GOLD 055C-1A10-01BD-379A
TEST(StreamUrl, RefusesAUserInTheAuthority)
{
    expectRefused("http://listener@a.example:80/x", UrlError::Credentials);
    expectRefused("http://listener:x@a.example/x", UrlError::Credentials);
    expectRefused("http://listener@/x", UrlError::Credentials);
    expectHost("http://a.example/p@q", "a.example");
}

// uses-cert: stamp GOLD AC91-75D9-0980-8D37
TEST(StreamUrl, ReadsAnIpv6Host)
{
    expectHost("http://[fe80::1]:8000/x", "[fe80::1]");
    expectHost("http://[::1]", "[::1]");
}

// uses-cert: stamp GOLD F748-666E-06B3-7C72
TEST(StreamUrl, HoldsFromEightToTwoHundredBytes)
{
    EXPECT_TRUE(StreamUrl::parse(urlOfLength(stream_test::kShortestUrl)));
    EXPECT_TRUE(StreamUrl::parse(urlOfLength(stream_test::kLongestUrl)));
    expectRefused(std::string_view("http://ab")
                      .substr(0, stream_test::kTooShortUrl),
                  UrlError::Length);
    expectRefused(urlOfLength(stream_test::kTooLongUrl), UrlError::Length);
    expectRefused("", UrlError::Length);
}

// uses-cert: stamp GOLD 8B1E-8512-8520-3F05
TEST(StreamUrl, RefusesSpacesControlsAndBytesOutsideAscii)
{
    expectRefused("http://a.example/a b", UrlError::Character);
    expectRefused("http://a.example/\r\nX: y", UrlError::Character);
    expectRefused("http://a.example/\x7f", UrlError::Character);
    expectRefused("http://a.example/\xc3\xa8", UrlError::Character);
    expectRefused(" http://a.example/", UrlError::Character);
}

// uses-cert: stamp GOLD 3C9F-4D4B-991D-74BF
TEST(StreamUrl, RefusesAnotherScheme)
{
    expectRefused("ftp://a.example/x", UrlError::Scheme);
    expectRefused("http:/a.example", UrlError::Scheme);
    expectRefused("a.example/radio", UrlError::Scheme);
}

// uses-cert: stamp GOLD 942C-F33F-0908-BEC6
TEST(StreamUrl, RefusesAUrlWithoutAHost)
{
    expectRefused("http:///x.mp3", UrlError::Host);
    expectRefused("http://:80/x", UrlError::Host);
    expectRefused("http://[]/x", UrlError::Host);
    expectRefused("http://[::1/x", UrlError::Host);
}

// uses-cert: stamp GOLD 5C9B-816F-0451-983A
TEST(StreamUrl, TakesOnlyPortsFromOneTo65535)
{
    EXPECT_TRUE(StreamUrl::parse("http://a.example:1/"));
    EXPECT_TRUE(StreamUrl::parse("http://a.example:65535/"));
    expectRefused("http://a.example:0/", UrlError::Port);
    expectRefused("http://a.example:65536/", UrlError::Port);
    expectRefused("http://a.example:/", UrlError::Port);
    expectRefused("http://a.example:8a/", UrlError::Port);
    expectRefused("http://a.example:-1/", UrlError::Port);
    expectRefused("http://a:1:2/x", UrlError::Port);
    expectRefused("http://[::1]8/x", UrlError::Port);
}

// uses-cert: stamp GOLD 399F-DA8C-D13A-6AA5
TEST(StreamUrl, ComparesByText)
{
    const auto one = StreamUrl::parse("http://a.example/1");
    const auto same = StreamUrl::parse("http://a.example/1");
    const auto other = StreamUrl::parse("http://a.example/2");
    ASSERT_TRUE(one && same && other);
    EXPECT_TRUE(*one == *same);
    EXPECT_FALSE(*one == *other);
}

}  // namespace
