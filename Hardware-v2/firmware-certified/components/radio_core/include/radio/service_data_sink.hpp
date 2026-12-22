// uses-cert: stamp-file GOLD 100B-1A30-7FB7-51E3
/// @file
/// Port of whoever takes the data blocks.
#pragma once

#include <cstdint>

#include "radio/service_data.hpp"

namespace radio {

/// A block that could not be delivered, or blocks the chip dropped.
enum class DataLoss : std::uint8_t { Discarded, Overflow };

/// Takes the blocks as they are read.
// uses-cert: stamp GOLD E4C0-C98B-3715-D182
class IServiceDataSink {
public:
    virtual ~IServiceDataSink() = default;

    /// One block; its payload is valid only during the call.
    virtual void accept(const ServiceDataBlock& block) = 0;

    /// Something was lost before it could be delivered.
    virtual void note(DataLoss loss) = 0;
};

}  // namespace radio
