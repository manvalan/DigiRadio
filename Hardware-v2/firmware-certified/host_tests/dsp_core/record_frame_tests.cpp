// uses-cert: stamp-file GOLD BA00-9913-20D2-8E4A
/// @file
/// Host tests of the frame of the stored sound records.

#include <algorithm>
#include <cstddef>

#include <gtest/gtest.h>

#include "dsp/record_frame.hpp"
#include "record_test_support.hpp"

namespace {

using namespace record_test;
using dsp::RecordError;
using dsp::SoundRecordKind;

/// A sealed scene record holding the test payload.
// uses-cert: stamp GOLD F7E2-C3B0-24E6-AF50
Bytes sealedPayload()
{
    Bytes bytes = dsp::openRecord(SoundRecordKind::Scene);
    bytes.insert(bytes.end(), kPayload.begin(), kPayload.end());
    return dsp::sealedRecord(bytes);
}

/// The error of reading the bytes as a scene record.
// uses-cert: stamp GOLD 5087-89AD-D459-7265
RecordError refusalOf(const Bytes& bytes)
{
    return dsp::payloadOf(bytes, SoundRecordKind::Scene).error();
}

}  // namespace

// uses-cert: stamp GOLD 9C7D-A1BE-7A8E-9C28
TEST(RecordFrame, TheRecordIsKindVersionPayloadAndCrc)
{
    const Bytes bytes = sealedPayload();

    ASSERT_EQ(bytes.size(), kPayload.size() + dsp::kRecordFrameBytes);
    EXPECT_EQ(bytes[dsp::kRecordKindOffset], 'S');
    EXPECT_EQ(bytes[dsp::kRecordVersionOffset], dsp::kRecordVersion);
}

// uses-cert: stamp GOLD AD03-5E29-1B07-054C
TEST(RecordFrame, ThePayloadComesBack)
{
    const Bytes bytes = sealedPayload();

    const auto payload = dsp::payloadOf(bytes, SoundRecordKind::Scene);

    ASSERT_TRUE(payload.has_value());
    EXPECT_TRUE(std::ranges::equal(*payload, kPayload));
}

// uses-cert: stamp GOLD 61F0-A127-BC8B-4EEE
TEST(RecordFrame, AnyDamagedByteIsCorrupt)
{
    const Bytes bytes = sealedPayload();

    for (std::size_t at = 0; at < bytes.size(); ++at) {
        EXPECT_EQ(refusalOf(flipped(bytes, at)), RecordError::Corrupt);
    }
}

// uses-cert: stamp GOLD 8E3D-E9CB-55C2-FBC1
TEST(RecordFrame, AShortRecordIsCorrupt)
{
    EXPECT_EQ(refusalOf(truncated(sealedPayload())), RecordError::Corrupt);
    EXPECT_EQ(refusalOf(Bytes{}), RecordError::Corrupt);
    EXPECT_EQ(refusalOf(dsp::openRecord(SoundRecordKind::Scene)),
              RecordError::Corrupt);
}

// uses-cert: stamp GOLD 80BD-41E5-61E1-6E6C
TEST(RecordFrame, ARecordOfAnotherKindIsCorrupt)
{
    const Bytes other = resealed(sealedPayload(), dsp::kRecordKindOffset,
                                 kUnknownKind);

    EXPECT_EQ(refusalOf(other), RecordError::Corrupt);
}

// uses-cert: stamp GOLD 9098-718E-0959-516E
TEST(RecordFrame, AHigherVersionIsNewer)
{
    const Bytes newer = resealed(sealedPayload(), dsp::kRecordVersionOffset,
                                 kNewerVersion);

    EXPECT_EQ(refusalOf(newer), RecordError::NewerVersion);
}

// uses-cert: stamp GOLD C9EB-8CB2-A494-94A8
TEST(RecordFrame, VersionZeroIsCorrupt)
{
    const Bytes none = resealed(sealedPayload(), dsp::kRecordVersionOffset,
                                kVersionZero);

    EXPECT_EQ(refusalOf(none), RecordError::Corrupt);
}
