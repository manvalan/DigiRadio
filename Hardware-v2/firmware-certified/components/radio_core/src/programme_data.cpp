// uses-cert: stamp-file GOLD 3C11-1FB2-DAF9-E619
/// @file
/// The data of the programme on air.

#include "radio/programme_data.hpp"

#include "radio/dls.hpp"

namespace radio {

// uses-cert: stamp GOLD D720-7C14-19CB-A2B8
ProgrammeData::ProgrammeData(MetadataBox& box, SlideIntake& slides) noexcept
    : box_(box), slides_(slides)
{
}

// uses-cert: stamp GOLD CC87-9A00-266D-EAC6
void ProgrammeData::follow(const Listening& now)
{
    if (now.service == onAir_) {
        return;
    }
    onAir_ = now.service;
    label_.clear();
    slides_.reset();
    publish();
}

// uses-cert: stamp GOLD C456-B136-C72C-E09D
void ProgrammeData::accept(const ServiceDataBlock& block)
{
    if (!isWanted(block)) {
        note(DataLoss::Discarded);
        return;
    }
    ++counters_.read;
    take(block);
    publish();
}

// uses-cert: stamp GOLD 65C8-FAF3-29EC-0C33
void ProgrammeData::note(DataLoss loss)
{
    if (loss == DataLoss::Overflow) {
        ++counters_.lost;
    } else {
        ++counters_.discarded;
    }
    publish();
}

// uses-cert: stamp GOLD 380E-DFB6-FD2A-90BA
bool ProgrammeData::isWanted(const ServiceDataBlock& block) const
{
    return onAir_ == block.from && block.state != ServiceState::Errored &&
           block.part.total.value() <= 1;
}

// uses-cert: stamp GOLD BCA0-FA7B-C682-0555
void ProgrammeData::take(const ServiceDataBlock& block)
{
    if (block.source == DataSource::PadLabel) {
        takeLabel(block.payload);
    } else if (block.source == DataSource::PadData &&
               block.dscty == DataServiceType::Mot) {
        slides_.accept(block.payload);
    }
}

// uses-cert: stamp GOLD 4170-CF1E-29ED-7E49
void ProgrammeData::takeLabel(std::span<const std::byte> payload)
{
    const auto parsed = parseDlsBlock(payload);
    if (parsed) {
        label_.apply(*parsed);
    } else {
        ++counters_.discarded;
    }
}

// uses-cert: stamp GOLD 7B36-BEFC-FE35-7D84
void ProgrammeData::publish()
{
    box_.publish({label_.view(), counters_, onAir_});
}

}  // namespace radio
