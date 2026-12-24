// uses-cert: stamp-file GOLD AF1D-6D30-1FDC-909D
/// @file
/// Sink of the firmware image that tells whether an update is running.

#include "boot/ota_activity_sink.hpp"

namespace boot {

// uses-cert: stamp GOLD 257B-8781-5621-22DD
OtaActivitySink::OtaActivitySink(IOtaSink& inner) noexcept : inner_(inner)
{
}

// uses-cert: stamp GOLD 5309-20A1-555E-2FA2
std::expected<void, SinkError> OtaActivitySink::begin(
    SlotNumber slot, core::Size<core::bytes> size)
{
    const auto began = inner_.begin(slot, size);
    running_.store(began.has_value());
    return began;
}

// uses-cert: stamp GOLD 3ADD-244B-40C4-F387
std::expected<void, SinkError> OtaActivitySink::write(
    std::span<const std::uint8_t> block)
{
    return inner_.write(block);
}

// uses-cert: stamp GOLD 1546-E151-E90A-D4E4
std::expected<void, SinkError> OtaActivitySink::finish()
{
    const auto finished = inner_.finish();
    running_.store(false);
    return finished;
}

// uses-cert: stamp GOLD FA69-8098-2050-7194
void OtaActivitySink::abort() noexcept
{
    running_.store(false);
    inner_.abort();
}

// uses-cert: stamp GOLD D03E-8FE7-F0D3-1A78
bool OtaActivitySink::inProgress() const
{
    return running_.load();
}

}  // namespace boot
