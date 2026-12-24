// uses-cert: stamp-file GOLD DC13-8287-698D-DEA6
/// @file
/// The moves of the installer.

#include "recovery/recovery_installer.hpp"

#include "recovery/image_check.hpp"
#include "recovery/install_gate.hpp"

namespace recovery {

// uses-cert: stamp GOLD 744E-349F-0410-A9D3
RecoveryInstaller::RecoveryInstaller(const InstallerPorts& ports,
                                     const RecoveryEntry& entry) noexcept
    : ports_(ports), entry_(&entry), journal_(ports.record, entry.fileDigest())
{
}

// uses-cert: stamp GOLD 3218-1A1E-CC01-6B5D
std::expected<InstallStage, InstallRefusal> RecoveryInstaller::tick()
{
    failure_.reset();
    move();
    if (failure_) {
        return std::unexpected(*failure_);
    }
    return stage_;
}

// uses-cert: stamp GOLD C512-D926-1786-5624
void RecoveryInstaller::move()
{
    switch (stage_) {
    case InstallStage::Idle:
    case InstallStage::Done:
    case InstallStage::Failed:
        open();
        break;
    case InstallStage::Fetching:
        fetch();
        break;
    case InstallStage::Verified:
        commit();
        break;
    case InstallStage::Recording:
        record();
        break;
    default:
        write();
        break;
    }
}

// uses-cert: stamp GOLD DDCB-A256-91FE-9DC4
void RecoveryInstaller::open()
{
    const auto passed = InstallGate::pass(ports_, *entry_);
    if (!passed) {
        halt(passed.error());
        return;
    }
    stage_ = InstallStage::Fetching;
}

// uses-cert: stamp GOLD 7B6C-A50F-3207-4CC4
void RecoveryInstaller::fetch()
{
    if (!ports_.source.fetch(*entry_)) {
        halt(InstallRefusal::Download);
        return;
    }
    const auto checked =
        ImageCheck::check(*entry_, ports_.source.image(), ports_.sha);
    if (!checked) {
        halt(checked.error());
        return;
    }
    stage_ = InstallStage::Verified;
}

// uses-cert: stamp GOLD DC8A-95D0-C9F9-3A4E
void RecoveryInstaller::commit()
{
    const auto counted = InstallGate::pass(ports_, *entry_)
                             .and_then([this] { return journal_.spendOne(); });
    if (!counted) {
        halt(counted.error());
        return;
    }
    writer_.emplace(ports_.flash, *entry_, ports_.source.image());
    stage_ = InstallStage::Erasing;
}

// uses-cert: stamp GOLD A9E9-6330-1C50-9B1C
void RecoveryInstaller::write()
{
    const auto moved = writer_->step();
    if (!moved) {
        halt(moved.error());
        return;
    }
    stage_ = *moved == InstallStage::Done ? InstallStage::Recording : *moved;
}

// uses-cert: stamp GOLD AE84-E1E2-771A-D19A
void RecoveryInstaller::record()
{
    const auto closed = journal_.close(InstallStage::Done);
    if (!closed) {
        halt(closed.error());
        return;
    }
    release();
    stage_ = InstallStage::Done;
}

// uses-cert: stamp GOLD 18B0-7FE3-6A1E-661B
InstallStage RecoveryInstaller::restingStage(InstallRefusal refusal) const
{
    if (refusal == InstallRefusal::AlreadyInstalled) {
        return InstallStage::Done;
    }
    const bool lastTryFailed = writer_.has_value() && journal_.exhausted();
    if (refusal == InstallRefusal::AttemptsExhausted || lastTryFailed) {
        return InstallStage::Failed;
    }
    return InstallStage::Idle;
}

// uses-cert: stamp GOLD F98A-564C-D87D-370E
void RecoveryInstaller::halt(InstallRefusal refusal)
{
    const InstallStage rest = restingStage(refusal);
    const bool recorded = rest == InstallStage::Idle ||
                          journal_.close(rest).has_value();
    failure_ = recorded ? refusal : InstallRefusal::Record;
    stage_ = recorded ? rest : InstallStage::Idle;
    release();
}

// uses-cert: stamp GOLD 93C0-38DF-B1D4-C3FF
void RecoveryInstaller::release()
{
    writer_.reset();
    ports_.source.discard();
}

}  // namespace recovery
