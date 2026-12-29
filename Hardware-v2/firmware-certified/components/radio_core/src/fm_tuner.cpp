// uses-cert: stamp-file GOLD 943A-6920-D7DC-DB95
/// @file
/// The FM tuner.

#include "radio/fm_tuner.hpp"

#include <array>

#include "radio/tuner_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD 5715-D997-E3DE-F17D
FmTuner::FmTuner(SiTransport& transport,
                 const IBootStatus& boot,
                 StcWaiter& stc) noexcept
    : link_(transport, boot, stc, Band::Fm)
{
}

// uses-cert: stamp GOLD C882-842A-F08B-896C
RadioStatus FmTuner::tune(const FmFrequency& frequency,
                          AntennaCapacitor capacitor)
{
    signal_.reset();
    return link_.requireBand()
        .and_then([&] { return startTune(frequency, capacitor); })
        .and_then([&] { return measure(StcAck::Clear); });
}

// uses-cert: stamp GOLD C3BB-6169-DBBF-EE90
RadioStatus FmTuner::refresh()
{
    signal_.reset();
    return link_.requireBand().and_then([&] {
        return measure(StcAck::Keep);
    });
}

// uses-cert: stamp GOLD 9ADC-EECD-832E-5E7A
std::optional<FmSignal> FmTuner::signal() const noexcept
{
    return signal_;
}

// uses-cert: stamp GOLD D3E6-C878-5C01-49E5
RadioStatus FmTuner::startTune(const FmFrequency& frequency,
                               AntennaCapacitor capacitor)
{
    return link_.send(fmRsqStatus(StcAck::Clear))
        .and_then([&] { return link_.send(fmTuneFreq(frequency, capacitor)); })
        .and_then([&] { return link_.waitStc(kFmStcTimeout); });
}

// uses-cert: stamp GOLD A7C4-A162-A4C5-ECDB
RadioStatus FmTuner::measure(StcAck ack)
{
    std::array<std::uint8_t, kFmRsqReplyBytes> buffer{};
    return link_.query(fmRsqStatus(ack), buffer)
        .and_then(parseFmRsq)
        .transform([&](FmSignal read) {
            read.acf = readAcf();
            signal_ = read;
        });
}

// uses-cert: stamp GOLD A95C-8147-098B-E6E3
std::optional<FmAcfState> FmTuner::readAcf()
{
    std::array<std::uint8_t, kFmAcfReplyBytes> buffer{};
    const auto state =
        link_.query(fmAcfStatus(), buffer).and_then(parseFmAcf);
    if (!state) {
        return std::nullopt;
    }
    return *state;
}

}  // namespace radio
