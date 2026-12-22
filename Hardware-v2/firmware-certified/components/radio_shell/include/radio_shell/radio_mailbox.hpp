// uses-cert: stamp-file GOLD 6E92-0584-58BF-52DE
/// @file
/// The command queue of the radio task.
#pragma once

#include <expected>
#include <mutex>
#include <optional>

#include "radio/time_seams.hpp"
#include "radio/wait_time.hpp"
#include "radio_api/radio_command_queue.hpp"
#include "radio_shell/mailbox_slots.hpp"
#include "radio_shell/radio_signals.hpp"

namespace radio_shell {

/// Implements radio_api::IRadioCommandQueue for any number of callers and
/// one radio task, which uses take() and complete().
// uses-cert: stamp GOLD 94C5-C945-9AF4-BE47
class RadioMailbox final : public radio_api::IRadioCommandQueue {
public:
    /// Both must outlive the mailbox.
    RadioMailbox(IRadioSignals& signals,
                 const radio::IClockMs& clock) noexcept;

    /// See the interface.
    [[nodiscard]] std::expected<radio::CommandStatus, radio_api::QueueFailure>
    submit(const radio::RadioCommand& command,
           radio::Deadline deadline) override;

    /// The next command, waiting at most that long for one. It may return
    /// empty sooner.
    [[nodiscard]] std::optional<TakenCommand> take(radio::WaitMs most);

    /// Hands the reply to the caller, unless it has left.
    void complete(const CommandTicket& ticket,
                  const radio::CommandStatus& status);

private:
    /// Waits for the reply until the deadline, then leaves.
    [[nodiscard]] std::expected<radio::CommandStatus, radio_api::QueueFailure>
    awaitReply(ReplySlot slot, radio::Deadline deadline);

    /// Claims the oldest command still within its deadline.
    [[nodiscard]] std::optional<TakenCommand> claimNow();

    /// The clock as a deadline.
    [[nodiscard]] radio::Deadline now() const;

    IRadioSignals& signals_;
    const radio::IClockMs& clock_;
    std::mutex mutex_;
    MailboxSlots slots_;
};

}  // namespace radio_shell
