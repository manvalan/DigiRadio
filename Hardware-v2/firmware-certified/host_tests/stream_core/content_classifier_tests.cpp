// uses-cert: stamp-file GOLD 7465-EEC6-70FB-FAB5
/// @file
/// The content type and the first bytes say what a station sends.

#include <gtest/gtest.h>

#include <string_view>
#include <vector>

#include "stream/content_classifier.hpp"
#include "stream_test_constants.hpp"

namespace {

using stream::ContentClassifier;
using stream::ContentKind;
using namespace stream_test;

// uses-cert: stamp GOLD 236D-6434-D706-E4D3
ContentKind kind(std::string_view type, std::string_view head)
{
    const std::vector<std::uint8_t> bytes(head.begin(), head.end());
    return ContentClassifier::kindOf(type, bytes);
}

// uses-cert: stamp GOLD EBC0-2385-D0AC-0A02
TEST(ContentClassifier, TakesTheKindTheTypeNames)
{
    EXPECT_EQ(kind("audio/mpeg", ""), ContentKind::Mp3);
    EXPECT_EQ(kind("audio/aac", ""), ContentKind::Aac);
    EXPECT_EQ(kind("audio/aacp", ""), ContentKind::Aac);
    EXPECT_EQ(kind("audio/x-mpegurl", ""), ContentKind::Playlist);
    EXPECT_EQ(kind("audio/mpegurl", ""), ContentKind::Playlist);
    EXPECT_EQ(kind("application/vnd.apple.mpegurl", ""),
              ContentKind::Playlist);
    EXPECT_EQ(kind("application/x-mpegurl", ""), ContentKind::Playlist);
    EXPECT_EQ(kind("audio/x-scpls", ""), ContentKind::Playlist);
}

// uses-cert: stamp GOLD 3E51-21AD-A447-F61B
TEST(ContentClassifier, IgnoresCaseAndParameters)
{
    EXPECT_EQ(kind("Audio/MPEG", ""), ContentKind::Mp3);
    EXPECT_EQ(kind(" audio/aacp ; charset=utf-8", ""), ContentKind::Aac);
}

// uses-cert: stamp GOLD 4EDF-2695-317F-4AF6
TEST(ContentClassifier, ANamedTypeWinsOverTheBytes)
{
    EXPECT_EQ(kind("audio/aacp", "ID3\x04"), ContentKind::Aac);
}

// uses-cert: stamp GOLD 2B11-76F4-8FA4-59A9
TEST(ContentClassifier, TheBytesDecideForAGenericType)
{
    EXPECT_EQ(kind("application/octet-stream", "ID3\x04"), ContentKind::Mp3);
    EXPECT_EQ(kind("text/plain", "#EXTM3U\nhttp://a.example/"),
              ContentKind::Playlist);
    EXPECT_EQ(kind("text/plain", "[PlayList]\nFile1=x"),
              ContentKind::Playlist);
    EXPECT_EQ(kind("", "\xef\xbb\xbf#EXTM3U\n"), ContentKind::Playlist);
    EXPECT_EQ(kind("", kMp3Frame), ContentKind::Mp3);
    EXPECT_EQ(kind("", kMp2v5Frame), ContentKind::Mp3);
    EXPECT_EQ(kind("", kAdtsFrame), ContentKind::Aac);
    EXPECT_EQ(kind("", kAdtsMpeg2Frame), ContentKind::Aac);
}

// uses-cert: stamp GOLD A9DB-BC8C-8749-ED57
TEST(ContentClassifier, SeesHlsInTheBytes)
{
    const std::string_view hls = "#EXTM3U\r\n#EXT-X-VERSION:3\r\n";
    EXPECT_EQ(kind("", hls), ContentKind::Hls);
    EXPECT_EQ(kind("application/vnd.apple.mpegurl", hls), ContentKind::Hls);
    EXPECT_EQ(kind("audio/x-mpegurl", hls), ContentKind::Hls);
}

// uses-cert: stamp GOLD CE14-FDDA-47DA-84CD
TEST(ContentClassifier, KnowsNothingElse)
{
    EXPECT_EQ(kind("", "OggS"), ContentKind::Unknown);
    EXPECT_EQ(kind("audio/ogg", "OggS"), ContentKind::Unknown);
    EXPECT_EQ(kind("text/html", "<html>"), ContentKind::Unknown);
    EXPECT_EQ(kind("", ""), ContentKind::Unknown);
    for (const std::string_view head :
         {kLayerOneFrame, kReservedVersion, kBadBitrate, kBadRate,
          kCutMp3Header, kCutAdtsHeader, kNoSyncWord}) {
        EXPECT_EQ(kind("", head), ContentKind::Unknown);
    }
}

}  // namespace
