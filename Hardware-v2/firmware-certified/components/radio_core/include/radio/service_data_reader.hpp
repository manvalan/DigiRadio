// uses-cert: stamp-file GOLD 10C0-892A-8672-4402
/// @file
/// Empties the data queue of the chip.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "radio/radio_error.hpp"
#include "radio/service_data.hpp"
#include "radio/service_data_constants.hpp"
#include "radio/service_data_sink.hpp"
#include "radio/tuner_link.hpp"

namespace radio {

/// The raw reply of one block. About 2 KB: keep it static.
// uses-cert: stamp GOLD 84DB-40C0-3D94-372D
struct ServiceBlockBuffer {
    std::array<std::uint8_t, kServiceReplyBytes> bytes{};
};

/// The one reader of GET_DIGITAL_SERVICE_DATA. Only for the radio task.
// uses-cert: stamp GOLD D525-62DB-1C9E-D151
class ServiceDataReader {
public:
    /// The buffer must outlive the reader.
    explicit ServiceDataReader(ServiceBlockBuffer& buffer) noexcept;

    /// Gives the sink the queued blocks, at most kDataBlocksPerDrain. A
    /// block too long for the buffer or malformed is noted as discarded;
    /// only the chip and the bus make it fail.
    [[nodiscard]] RadioStatus drain(TunerLink& link, IServiceDataSink& sink);

private:
    /// Looks at the queue without taking from it.
    [[nodiscard]] RadioResult<QueueStatus> peek(TunerLink& link);

    /// Takes the next block and reads its header, then all of it.
    [[nodiscard]] RadioStatus takeOne(TunerLink& link,
                                      IServiceDataSink& sink);

    /// Reads the bytes of the block taken and gives it to the sink.
    [[nodiscard]] RadioStatus deliver(TunerLink& link,
                                      std::size_t bytes,
                                      IServiceDataSink& sink);

    ServiceBlockBuffer& buffer_;
};

}  // namespace radio
