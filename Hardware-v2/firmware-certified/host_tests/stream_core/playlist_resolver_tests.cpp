// uses-cert: stamp-file GOLD 3C64-A044-BD04-BC10
/// @file
/// A playlist gives the address of the station, or says why not.

#include <gtest/gtest.h>

#include <string_view>

#include "stream/playlist_resolver.hpp"
#include "stream_test_constants.hpp"

namespace {

using stream::PlaylistError;
using stream::PlaylistResolver;

// uses-cert: stamp GOLD F5C9-6FF9-3A58-C924
void expectUrl(std::string_view body, std::string_view url)
{
    const auto found = PlaylistResolver().urlIn(body);
    ASSERT_TRUE(found.has_value()) << body;
    EXPECT_EQ(found->text(), url) << body;
}

// uses-cert: stamp GOLD 03BE-F722-E1B9-A971
void expectError(std::string_view body, PlaylistError error)
{
    const auto found = PlaylistResolver().urlIn(body);
    ASSERT_FALSE(found.has_value()) << body;
    EXPECT_EQ(found.error(), error) << body;
}

// uses-cert: stamp GOLD 1274-F304-3B69-226B
TEST(PlaylistResolver, TakesTheFirstAddressOfAnM3u)
{
    expectUrl("http://a.example/1\nhttp://a.example/2\n",
              "http://a.example/1");
    expectUrl("\xef\xbb\xbf#EXTM3U\r\n#EXTINF:-1,Radio\r\n\r\n"
              "  http://a.example/1 \r\n",
              "http://a.example/1");
    expectUrl("#http://no.example/\rhttps://a.example/2",
              "https://a.example/2");
}

// uses-cert: stamp GOLD 43C9-2FE7-B4A8-C179
TEST(PlaylistResolver, PassesOverLinesThatAreNoAddress)
{
    expectUrl("relative/path.mp3\nhttp://a.example/1",
              "http://a.example/1");
}

// uses-cert: stamp GOLD 8CB5-87B3-EE17-FF7F
TEST(PlaylistResolver, TakesTheSmallestEntryOfAPls)
{
    expectUrl("[playlist]\r\nNumberOfEntries=2\r\n"
              "File2=http://a.example/2\r\nTitle2=Two\r\n"
              "file1 = http://a.example/1\r\nVersion=2\r\n",
              "http://a.example/1");
    expectUrl("[PLAYLIST]\nFile10=http://a.example/10\n"
              "File9=http://a.example/9",
              "http://a.example/9");
}

// uses-cert: stamp GOLD D123-7859-2BEC-380B
TEST(PlaylistResolver, PassesOverBrokenEntriesOfAPls)
{
    expectUrl("[playlist]\nFile1=c:\\a.mp3\nFileX=http://a.example/x\n"
              "File3\nFile4=http://a.example/4",
              "http://a.example/4");
}

// uses-cert: stamp GOLD 148A-ADD1-69F8-9509
TEST(PlaylistResolver, RefusesHls)
{
    expectError("#EXTM3U\n#EXT-X-STREAM-INF:BANDWIDTH=1\n"
                "http://a.example/low.m3u8",
                PlaylistError::Hls);
}

// uses-cert: stamp GOLD EE85-1A41-F0F7-CBA4
TEST(PlaylistResolver, SaysWhenThereIsNoAddress)
{
    expectError("", PlaylistError::NoUrl);
    expectError("#EXTM3U\n# nothing\n", PlaylistError::NoUrl);
    expectError("<html><body>404</body></html>", PlaylistError::NoUrl);
    expectError("[playlist]\nNumberOfEntries=0\n", PlaylistError::NoUrl);
}

// uses-cert: stamp GOLD A66D-D3BF-1CD5-3772
TEST(PlaylistResolver, CallsTheFourthHopALoop)
{
    PlaylistResolver resolver;
    for (std::size_t hop = 0; hop < stream_test::kAllowedHops; ++hop) {
        resolver.countHop();
        EXPECT_TRUE(resolver.urlIn("http://a.example/1")) << hop;
    }
    resolver.countHop();
    const auto fourth = resolver.urlIn("http://a.example/1");
    ASSERT_FALSE(fourth);
    EXPECT_EQ(fourth.error(), PlaylistError::PlaylistLoop);
}

// uses-cert: stamp GOLD 4EA6-0D21-422E-927E
TEST(PlaylistResolver, StartsAgainAfterARestart)
{
    PlaylistResolver resolver;
    for (std::size_t hop = 0; hop <= stream_test::kAllowedHops; ++hop) {
        resolver.countHop();
    }
    resolver.restart();
    EXPECT_TRUE(resolver.urlIn("http://a.example/1"));
}

}  // namespace
