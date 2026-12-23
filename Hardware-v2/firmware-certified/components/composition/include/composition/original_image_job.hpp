// uses-cert: stamp-file GOLD 6E29-DB9D-0442-682D
/// @file
/// The search of the original image, as a job of the long worker.
#pragma once

#include <array>
#include <atomic>
#include <mutex>
#include <optional>

#include "boot/original_image.hpp"
#include "boot/slot_table.hpp"
#include "composition/original_image_constants.hpp"
#include "net_shell/background_job.hpp"

namespace composition {

/// Finds which slot holds the original image and reads its digest, once per
/// boot: both are slow. It only reads. Each run reads again only what failed
/// before, and after kOriginalReadAttempts runs nothing more is read. Any
/// task may ask what is known.
// uses-cert: stamp GOLD A774-5F3A-33FF-C82E
class OriginalImageJob final : public net_shell::IBackgroundJob,
                               public boot::IOriginalImage {
public:
    /// Reads through the table and the digest, which must outlive the job.
    OriginalImageJob(boot::ISlotTable& slots,
                     const boot::ISlotDigest& digest) noexcept;

    /// One search. It blocks while the flash is scanned and hashed.
    void run() override;

    /// What the runs have found; never touches the flash.
    [[nodiscard]] boot::OriginalImage known() const override;

    /// Whether another run could still find something.
    [[nodiscard]] bool pending() const noexcept;

private:
    void readContents();
    void readDigest(boot::OriginalImage& found) const;
    [[nodiscard]] bool isComplete(const boot::OriginalImage& found) const;

    boot::ISlotTable& slots_;
    const boot::ISlotDigest& digest_;
    /// What each slot holds, once read; only run() touches it.
    std::array<std::optional<boot::SlotContent>, boot::kOtaSlotCount>
        contents_{};
    std::atomic<std::uint8_t> attemptsLeft_{kOriginalReadAttempts};
    /// Guards found_.
    mutable std::mutex mutex_;
    boot::OriginalImage found_{};
};

}  // namespace composition
