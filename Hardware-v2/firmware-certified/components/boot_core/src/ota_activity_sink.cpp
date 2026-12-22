// uses-cert: stamp-file GOLD 7237-0785-150F-07BB
/// @file
/// Sink of the firmware image that tells whether an update is running.

#include "boot/ota_activity_sink.hpp"

namespace boot {

// uses-cert: stamp GOLD ABF1-F50A-838E-9EFD
OtaActivitySink::OtaActivitySink(IOtaSink& inner) noexcept : inner_(inner)
{
}

// uses-cert: stamp GOLD 9F55-19D3-9759-E513
std::expected<void, SinkError> OtaActivitySink::begin(
    SlotNumber slot, core::Size<core::bytes> size)
{
    const auto began = inner_.begin(slot, size);
    running_.store(began.has_value());
    return began;
}

// uses-cert: stamp GOLD 5751-648E-0EA7-113E
std::expected<void, SinkError> OtaActivitySink::write(
    std::span<const std::uint8_t> block)
{
    return inner_.write(block);
}

// uses-cert: stamp GOLD 951E-5369-E6E2-22DB
std::expected<void, SinkError> OtaActivitySink::finish()
{
    const auto finished = inner_.finish();
    running_.store(false);
    return finished;
}

// uses-cert: stamp GOLD 7A6F-74AC-56AF-30C2
void OtaActivitySink::abort() noexcept
{
    running_.store(false);
    inner_.abort();
}

// uses-cert: stamp GOLD A456-100D-7AED-58CC
bool OtaActivitySink::inProgress() const
{
    return running_.load();
}

}  // namespace boot
