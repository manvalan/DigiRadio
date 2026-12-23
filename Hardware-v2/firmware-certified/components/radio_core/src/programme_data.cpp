// uses-cert: stamp-file GOLD DE92-6950-5649-7AA9
/// @file
/// The data of the programme on air.

#include "radio/programme_data.hpp"

#include "radio/dls.hpp"

namespace radio {

// uses-cert: stamp GOLD EF48-C815-AB3E-8F4C
ProgrammeData::ProgrammeData(MetadataBox& box, SlideIntake& slides) noexcept
    : box_(box), slides_(slides)
{
}

// uses-cert: stamp GOLD EAEA-B9BC-8AD7-9C4B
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

// uses-cert: stamp GOLD C135-D2F5-DDED-D67B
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

// uses-cert: stamp GOLD EA45-AD2B-A838-52D5
void ProgrammeData::note(DataLoss loss)
{
    if (loss == DataLoss::Overflow) {
        ++counters_.lost;
    } else {
        ++counters_.discarded;
    }
    publish();
}

// uses-cert: stamp GOLD 9675-3166-91BE-3C8F
bool ProgrammeData::isWanted(const ServiceDataBlock& block) const
{
    return onAir_ == block.from && block.state != ServiceState::Errored &&
           block.part.total.value() <= 1;
}

// uses-cert: stamp GOLD 612F-72AE-EF2C-8334
void ProgrammeData::take(const ServiceDataBlock& block)
{
    if (block.source == DataSource::PadLabel) {
        takeLabel(block.payload);
    } else if (block.source == DataSource::PadData &&
               block.dscty == DataServiceType::Mot) {
        slides_.accept(block.payload);
    }
}

// uses-cert: stamp GOLD B7D6-6715-E19C-858D
void ProgrammeData::takeLabel(std::span<const std::byte> payload)
{
    const auto parsed = parseDlsBlock(payload);
    if (parsed) {
        label_.apply(*parsed);
    } else {
        ++counters_.discarded;
    }
}

// uses-cert: stamp GOLD 9355-D69F-75B3-2D67
void ProgrammeData::publish()
{
    box_.publish({label_.view(), counters_, onAir_});
}

}  // namespace radio
