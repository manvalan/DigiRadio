// uses-cert: stamp-file GOLD 5741-0C9E-956D-8A33
/// @file
/// The read-only check of the self boot EEPROM, on a person's command.
#pragma once

#include <expected>
#include <mutex>
#include <optional>
#include <variant>

#include "core/ids.hpp"
#include "core/point.hpp"
#include "dsp/selfboot_image.hpp"
#include "dsp/u14_gate.hpp"
#include "dsp/u14_ports.hpp"
#include "dsp/u14_read_job.hpp"
#include "dsp/u14_types.hpp"
#include "dsp/u14_writer_session.hpp"
#include "platform/explicit_command.hpp"

namespace dsp {

/// The request to read U14 and compare it. Only a command sent over HTTP
/// makes one.
// uses-cert: stamp GOLD A522-E0D5-1145-7AF2
class U14Check {
public:
    /// WrongSource for any other channel.
    // uses-cert: stamp GOLD 5DB1-8BE9-FC9D-4E69
    [[nodiscard]] static std::expected<U14Check, U14Refusal> make(
        const platform::ExplicitCommand& command) noexcept
    {
        if (command.source() != platform::CommandSource::Http) {
            return std::unexpected(U14Refusal::WrongSource);
        }
        return U14Check{};
    }

private:
    U14Check() noexcept = default;
};

/// Why the last operation ended without a verdict.
using U14Failure = std::variant<U14Error, U14Refusal>;

/// What is known of U14. It lives in RAM: after a restart nothing is known.
// uses-cert: stamp GOLD 64E8-9E21-6A9A-4955
struct U14Report {
    /// Verdict of the last complete read.
    U14State state = U14State::NotVerified;
    /// What happens now.
    U14Phase phase = U14Phase::Idle;
    /// Why the last operation did not finish.
    std::optional<U14Failure> failure{};
    /// Signature of the last finished read.
    std::optional<U14Signature> signature{};
    /// CRC-32 of the whole content read.
    std::optional<core::Crc32> observed{};
    /// Share of the content read.
    core::Ratio<core::percent> done{0};
    /// When the last operation ended.
    std::optional<core::Instant<core::ms>> checkedAt{};
};

/// The steps the operation is made of.
// uses-cert: stamp GOLD 1C37-4ADA-4DDD-8195
struct U14Jobs {
    /// Puts the writer program in the DSP.
    U14WriterSession& writer;
    /// Reads the EEPROM through it.
    U14ReadJob& read;
};

/// Lends the DSP, loads the writer, reads U14, compares and gives the DSP
/// back, whatever happened. step() belongs to the task that owns the bus;
/// request(), report() and activity() may be called from any task.
// uses-cert: stamp GOLD 9EEE-DDA3-D841-56DC
class U14Service final : public IDspJob, public IU14Activity {
public:
    /// Everything referred to must outlive the service.
    // uses-cert: stamp GOLD C475-08DF-3725-6AE9
    U14Service(U14Gate gate, U14Jobs jobs, const SelfBootImage& image,
        IDspMaintenance& dsp) noexcept
        : gate_(gate), jobs_(jobs), image_(image), dsp_(dsp) {}

    /// Accepts one read; the DSP task carries it out, and the audio stops
    /// until it ends. A refusal touches nothing.
    [[nodiscard]] std::expected<void, U14Refusal> request(U14Check check);

    /// One step of the accepted read.
    void step(BootInstant now) override;

    /// What is known.
    [[nodiscard]] U14Report report() const;

    /// Reading from the accepted request to the end.
    [[nodiscard]] U14Activity activity() const override;

private:
    void begin(BootInstant now);
    void advance(BootInstant now);
    void readOn(BootInstant now);
    std::optional<U14Failure> openWriter();
    void conclude(BootInstant now, std::optional<U14Failure> failure);
    U14Report reportAt(
        BootInstant now, const std::optional<U14Failure>& failure) const;

    U14Gate gate_;
    U14Jobs jobs_;
    const SelfBootImage& image_;
    IDspMaintenance& dsp_;
    U14Report report_;
    mutable std::mutex mutex_;
};

}  // namespace dsp
