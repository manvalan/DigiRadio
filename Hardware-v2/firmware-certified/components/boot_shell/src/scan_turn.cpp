// uses-cert: stamp-file GOLD F9BD-FD85-5B47-1BFC
/// @file
/// Numbering of the turns and matching of the ends of scan to them.

#include "boot_shell/scan_turn.hpp"

#include <utility>

namespace boot_shell {

// uses-cert: stamp GOLD 4C24-9817-56B4-8020
std::optional<TurnNumber> ScanTurn::tryTake()
{
    if (!free_.try_acquire()) {
        return std::nullopt;
    }
    open();
    return number();
}

// uses-cert: stamp GOLD C92B-4498-13B4-086D
void ScanTurn::open()
{
    const std::lock_guard lock(mutex_);
    current_ = TurnNumber{std::to_underlying(current_) + 1};
    end_ = ScanProgress::Running;
    dropped_ = false;
}

// uses-cert: stamp GOLD 56AC-69CA-6EFF-68D0
TurnNumber ScanTurn::number() const
{
    const std::lock_guard lock(mutex_);
    return current_;
}

// uses-cert: stamp GOLD D798-B31E-AD38-8513
void ScanTurn::release()
{
    free_.release();
}

// uses-cert: stamp GOLD C904-3441-862E-5C13
void ScanTurn::announceEnd(ScanProgress end)
{
    const std::lock_guard lock(mutex_);
    if (owed_) {
        owed_ = false;
        dropped_ = true;
        return;
    }
    end_ = end;
}

// uses-cert: stamp GOLD 97C5-387E-2A7B-1442
ScanProgress ScanTurn::progress(TurnNumber turn) const
{
    const std::lock_guard lock(mutex_);
    return turn == current_ ? end_ : ScanProgress::Running;
}

// uses-cert: stamp GOLD 6332-3C4E-B3FF-D550
void ScanTurn::oweEnd()
{
    const std::lock_guard lock(mutex_);
    owed_ = !dropped_;
}

}  // namespace boot_shell
