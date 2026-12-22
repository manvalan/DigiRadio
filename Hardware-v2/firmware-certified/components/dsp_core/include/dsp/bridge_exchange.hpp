// uses-cert: stamp-file GOLD B5C5-CDD9-6BC5-D0A9
/// @file
/// Hand over of one bridge request from the network task to the DSP task.
#pragma once

#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <expected>
#include <mutex>
#include <optional>
#include <vector>

#include "dsp/dsp_error.hpp"
#include "dsp/sigma_protocol.hpp"

namespace dsp {

/// What the DSP task answers to one request.
// uses-cert: stamp GOLD FB85-5FD5-26D5-7EF3
struct BridgeReply {
    /// Whether it was carried out.
    std::expected<void, DspError> outcome{};
    /// Bytes to send back: nothing for a write.
    std::vector<std::uint8_t> response{};
};

/// Room for one request: there is one client and it waits for each answer.
/// The network task calls exchange(), the DSP task the rest.
// uses-cert: stamp GOLD 1DDA-EA42-8259-8F71
class BridgeExchange {
public:
    /// Hands over the request and waits for its reply. Busy while an
    /// earlier one is still being carried out. Without a reply in time:
    /// Timeout means it was never taken and never will be; OutcomeUnknown
    /// means it was in progress.
    [[nodiscard]] std::expected<BridgeReply, DspError> exchange(
        SigmaRequest request, std::chrono::milliseconds timeout);

    /// Waits at most this long for a request and takes it.
    [[nodiscard]] std::optional<SigmaRequest> take(
        std::chrono::milliseconds wait);

    /// Answers the request taken.
    void complete(BridgeReply reply);

    /// Answers a queued or taken request with the cause, without bytes.
    void abandon(DspError cause);

private:
    /// Where the request stands.
    enum class Stage : std::uint8_t {
        Empty,
        Queued,
        Taken,
        Answered,
        /// Taken, and its sender gave up.
        Abandoned,
    };

    /// The one request and its answer.
    // uses-cert: stamp GOLD FE33-7A9B-1625-C322
    struct Slot {
        Stage stage = Stage::Empty;
        std::optional<SigmaRequest> request{};
        BridgeReply reply{};
    };

    [[nodiscard]] static DspError giveUp(Slot& slot);

    std::mutex mutex_;
    std::condition_variable changed_;
    Slot slot_{};
};

}  // namespace dsp
