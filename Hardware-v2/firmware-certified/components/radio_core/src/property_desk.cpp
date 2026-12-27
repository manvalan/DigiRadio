// uses-cert: stamp-file GOLD 38BA-80DB-FFD1-723E
/// @file
/// Carries out the property commands of the trial image on the radio task.

#include "radio/property_desk.hpp"

#include <array>
#include <bit>
#include <cstdint>

#include "radio/property_reply.hpp"

namespace radio {

namespace {

using WordBuffer = std::array<std::uint8_t, kWordReplyRawBytes>;

}  // namespace

// uses-cert: stamp GOLD 096C-02A0-A91A-68A5
PropertyDesk::PropertyDesk(RadioHardware& radio,
                           IPropertyWrites* writes) noexcept
    : radio_(radio), writes_(writes)
{
}

// uses-cert: stamp GOLD A627-998D-DA3B-E573
RadioStatus PropertyDesk::run(const command::ChipProperty& request)
{
    answer_.reset();
    return std::visit([this](const auto& each) { return apply(each); },
                      request);
}

// uses-cert: stamp GOLD 6AB7-389A-8068-5909
std::optional<ChipAnswer> PropertyDesk::answer() const noexcept
{
    return answer_;
}

// uses-cert: stamp GOLD 7D39-E6FC-D708-EF0F
RadioStatus PropertyDesk::apply(const command::ReadProperty& read)
{
    WordBuffer buffer{};
    return runningLink()
        .and_then([&](TunerLink* link) {
            return link->query(getProperty(read.address), buffer);
        })
        .and_then([](const SiReply& reply) {
            return parsePropertyReply(reply);
        })
        .transform([this](PropertyWord word) { answer_ = word.raw(); });
}

// uses-cert: stamp GOLD A00F-B8C5-DC58-2FEA
RadioStatus PropertyDesk::apply(const command::WriteProperty& write)
{
    return runningBand().and_then(
        [&](Band band) { return keep(band, write); });
}

// uses-cert: stamp GOLD DD7D-A37E-ADAA-F361
RadioStatus PropertyDesk::apply(const command::ReadTestRssi&)
{
    WordBuffer buffer{};
    return runningLink()
        .and_then([&](TunerLink* link) {
            return link->query(testGetRssi(), buffer);
        })
        .and_then([](const SiReply& reply) { return parseTestRssi(reply); })
        .transform([this](FineRssi rssi) {
            answer_ = std::bit_cast<std::uint16_t>(rssi.q8);
        });
}

// uses-cert: stamp GOLD BD26-5C2C-5524-9C9D
RadioStatus PropertyDesk::apply(const command::ForgetWrites&)
{
    if (writes_ != nullptr) {
        writes_->clear();
    }
    return {};
}

// uses-cert: stamp GOLD FACB-DB1F-235B-D8F3
RadioStatus PropertyDesk::keep(Band band,
                               const command::WriteProperty& write)
{
    if (writes_ == nullptr || !writes_->hasRoom(band, write.address)) {
        answer_ = std::unexpected(TrialError::Full);
        return std::unexpected(RadioError::BadArgument);
    }
    // Kept only once the chip took it: a refused value is never sent again.
    return runningLink()
        .and_then([&](TunerLink* link) {
            return link->send(
                setProperty(RawProperties::of(write.address, write.word)));
        })
        .transform([&] {
            writes_->adopt(band, write.address, write.word);
            answer_ = write.word.raw();
        });
}

// uses-cert: stamp GOLD C773-471D-3159-3656
RadioResult<Band> PropertyDesk::runningBand() const noexcept
{
    const RadioBoot chip = radio_.band.chip();
    if (chip.run != ChipRun::Booted || !chip.band.has_value()) {
        return std::unexpected(RadioError::NotBooted);
    }
    return *chip.band;
}

// uses-cert: stamp GOLD 6590-F894-8C49-3461
RadioResult<TunerLink*> PropertyDesk::runningLink() const noexcept
{
    return runningBand().transform([this](Band band) {
        return band == Band::Fm ? &radio_.fmLink : &radio_.dabLink;
    });
}

}  // namespace radio
