// uses-cert: stamp-file GOLD 074C-341C-9C18-A0F8
/// @file
/// The data of the programme on air.

#include "radio/programme_data.hpp"

#include "radio/dls.hpp"

namespace radio {

// uses-cert: stamp GOLD 2A8A-1FAF-1DDA-2354
ProgrammeData::ProgrammeData(MetadataBox& box) noexcept : box_(box) {}

// uses-cert: stamp GOLD 8329-7F4E-BF45-6DF5
void ProgrammeData::follow(const Listening& now)
{
    if (now.service == onAir_) {
        return;
    }
    onAir_ = now.service;
    label_.clear();
    publish();
}

// uses-cert: stamp GOLD 71E7-D048-8E53-9CCD
void ProgrammeData::accept(const ServiceDataBlock& block)
{
    if (!isWanted(block)) {
        note(DataLoss::Discarded);
        return;
    }
    ++counters_.read;
    if (block.source == DataSource::PadLabel) {
        takeLabel(block.payload);
    }
    publish();
}

// uses-cert: stamp GOLD 1324-2AD1-750A-B620
void ProgrammeData::note(DataLoss loss)
{
    if (loss == DataLoss::Overflow) {
        ++counters_.lost;
    } else {
        ++counters_.discarded;
    }
    publish();
}

// uses-cert: stamp GOLD 1685-204D-21A2-AE3B
bool ProgrammeData::isWanted(const ServiceDataBlock& block) const
{
    return onAir_ == block.from && block.state != ServiceState::Errored &&
           block.part.total.value() <= 1;
}

// uses-cert: stamp GOLD 21D6-F8DF-B5E5-06A1
void ProgrammeData::takeLabel(std::span<const std::byte> payload)
{
    const auto parsed = parseDlsBlock(payload);
    if (parsed) {
        label_.apply(*parsed);
    } else {
        ++counters_.discarded;
    }
}

// uses-cert: stamp GOLD 0910-D2E8-76D6-179C
void ProgrammeData::publish()
{
    box_.publish({label_.view(), counters_});
}

}  // namespace radio
