// uses-cert: stamp-file GOLD 0ADE-FDC1-E305-F8F2
/// @file
/// Port of whoever takes the data blocks.
#pragma once

#include <cstdint>

#include "radio/service_data.hpp"

namespace radio {

/// A block that could not be delivered, or blocks the chip dropped.
enum class DataLoss : std::uint8_t { Discarded, Overflow };

/// Takes the blocks as they are read.
// uses-cert: stamp GOLD 534C-F1DC-177C-CE4F
class IServiceDataSink {
public:
    virtual ~IServiceDataSink() = default;

    /// One block; its payload is valid only during the call.
    virtual void accept(const ServiceDataBlock& block) = 0;

    /// Something was lost before it could be delivered.
    virtual void note(DataLoss loss) = 0;
};

}  // namespace radio
