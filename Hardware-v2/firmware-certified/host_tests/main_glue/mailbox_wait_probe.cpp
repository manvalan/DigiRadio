// uses-cert: stamp-file GOLD 35CE-C084-FDCB-862E
/// @file
/// The linker sends AudioMailbox::awaitResult through here (--wrap, see
/// CMakeLists.txt): the mailbox has no seam, and the wait a command is
/// granted is seen nowhere else without spending it.

#include "main_glue/mailbox_wait_probe.hpp"

#include <expected>

#include "dsp/audio_mailbox.hpp"

namespace app_test {

std::atomic<Waits*> MailboxWaitProbe::into_{nullptr};

// uses-cert: stamp GOLD 9499-FC1D-BE11-4A22
MailboxWaitProbe::MailboxWaitProbe(Waits& into)
{
    into_ = &into;
}

// uses-cert: stamp GOLD A8FA-6849-7AD1-C454
MailboxWaitProbe::~MailboxWaitProbe()
{
    into_ = nullptr;
}

// uses-cert: stamp GOLD 90B0-C17B-B915-49E6
void MailboxWaitProbe::note(std::chrono::milliseconds wait)
{
    if (Waits* const into = into_.load()) {
        into->push_back(wait);
    }
}

}  // namespace app_test

// The two names are those of CMakeLists.txt, which defines them.
extern "C" {

/// The mailbox's own awaitResult.
std::expected<void, dsp::DspError> DIGIRADIO_REAL_AWAIT(
    dsp::AudioMailbox* mailbox, dsp::AudioMailbox::Ticket ticket,
    std::chrono::milliseconds timeout);

/// What the callers reach instead of it.
// uses-cert: stamp GOLD 23E7-50D5-2102-BFB3
std::expected<void, dsp::DspError> DIGIRADIO_PROBED_AWAIT(
    dsp::AudioMailbox* mailbox, dsp::AudioMailbox::Ticket ticket,
    std::chrono::milliseconds timeout)
{
    app_test::MailboxWaitProbe::note(timeout);
    return DIGIRADIO_REAL_AWAIT(mailbox, ticket, timeout);
}

}  // extern "C"
