// uses-cert: stamp-file GOLD E349-5814-560E-2457
/// @file
/// A scripted RDS FIFO over the fake SPI device.
#pragma once

#include <string_view>

#include "fake_radio_spi.hpp"
#include "rds_station.hpp"

namespace radio_test {

/// Queues one FM_RDS_STATUS exchange: the CTS poll and the reply.
// uses-cert: stamp GOLD 3D14-72ED-10F8-D12A
inline void queueReply(FakeRadioSpi& spi, const RdsFrame& frame,
                       std::uint8_t used, std::uint8_t flags = kFlagSync)
{
    spi.addReply(rdsReply(frame, used, flags), 2);
}

/// The 0B frame of one segment of an eight-character name.
// uses-cert: stamp GOLD F24C-AC9B-2CA9-EA5A
[[nodiscard]] inline RdsFrame psFrame(std::string_view name,
                                      std::size_t segment) noexcept
{
    const auto blockB = static_cast<std::uint16_t>(kType0B + segment);
    return {{kPi, blockB, kPi, pairOf(name, segment * 2)}, 0};
}

/// Queues the four segments of a name twice, as one full FIFO of eight.
// uses-cert: stamp GOLD 6E37-1184-4121-CC9E
inline void queueName(FakeRadioSpi& spi, std::string_view name)
{
    for (std::size_t i = 0; i < kNameGroups; ++i) {
        queueReply(spi, psFrame(name, i % kPsSegmentCount),
                   static_cast<std::uint8_t>(kNameGroups - i));
    }
}

}  // namespace radio_test
