// uses-cert: stamp-file GOLD 0463-C09E-5025-17FB
/// @file
/// Sink of the firmware image that tells whether an update is running.

#include "boot/ota_activity_sink.hpp"

namespace boot {

// uses-cert: stamp GOLD 0FDA-54F2-6598-9962
OtaActivitySink::OtaActivitySink(IOtaSink& inner) noexcept : inner_(inner)
{
}

// uses-cert: stamp GOLD B18E-3CAC-2D3E-89C8
std::expected<void, SinkError> OtaActivitySink::begin(std::uint8_t slot,
                                                      std::size_t size)
{
    const auto began = inner_.begin(slot, size);
    running_.store(began.has_value());
    return began;
}

// uses-cert: stamp GOLD A07B-517F-4F84-0EB5
std::expected<void, SinkError> OtaActivitySink::write(
    std::span<const std::uint8_t> block)
{
    return inner_.write(block);
}

// uses-cert: stamp GOLD 5472-1DD5-E2A7-A036
std::expected<void, SinkError> OtaActivitySink::finish()
{
    const auto finished = inner_.finish();
    running_.store(false);
    return finished;
}

// uses-cert: stamp GOLD 96AF-2704-E2E2-BD44
void OtaActivitySink::abort() noexcept
{
    running_.store(false);
    inner_.abort();
}

// uses-cert: stamp GOLD DEE5-7C53-D6C7-1240
bool OtaActivitySink::inProgress() const
{
    return running_.load();
}

}  // namespace boot
