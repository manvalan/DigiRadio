// uses-cert: stamp-file GOLD D276-73ED-66FB-D9E5
/// @file
/// Composition of the radio: its seams, its tuner routes and its start.
#include "radio_wiring.hpp"

namespace firmware {

/// The records read and write the production NVS and the EEPROM U1.
// uses-cert: stamp GOLD CA1E-0E6B-77BD-447C
RadioSeamParts::RadioSeamParts(boot_shell::IEspNvsApi& nvs,
                               storage::Eeprom24& eeprom)
    : crystal(nvs), legacy(eeprom), following(nvs)
{
}

/// The radio reads the analog gate through the same view as the confirm.
// uses-cert: stamp GOLD FCA0-AEDF-22A8-8796
RadioSide::RadioSide(const ServicesParts& parts,
                     const boot::IAnalogView& analog)
    : seams(parts.storage.nvs, parts.platform.memory.eeprom),
      analog(analog)
{
}

/// Every tuner route goes through the command gate of the HTTP channel.
// uses-cert: stamp GOLD D934-E605-579C-7C84
TunerRoutes::TunerRoutes(api::ITunerControl& tuner,
                         const api::ICommandGate& gate) noexcept
    : status(tuner, gate),
      services(tuner, gate),
      tune(tuner, gate),
      play(tuner, gate),
      seek(tuner, gate)
{
}

namespace {

/// The lines, the SPI, the flash and the records of the radio. RSTB, SMODE
/// and INTB are the objects of the analog bank, the ones the gate floats.
// uses-cert: stamp GOLD 3128-37AF-5AAB-ABFF
radio_shell::RadioBoardSeams radioBoardOf(RadioSide& radio,
                                          PlatformSide& side)
{
    auto& pins = side.analog;
    RadioSeamParts& seams = radio.seams;
    return radio_shell::RadioBoardSeams{
        .analog = radio.analog,
        .rstb = pins.at<platform::kPinSi4684Rstb.value()>(),
        .smode = pins.at<platform::kPinSi4684Smode.value()>(),
        .intb = pins.at<platform::kPinSi4684Intb.value()>(),
        .spi = seams.spi,
        .flash = seams.flash,
        .records = {{seams.crystal, seams.legacy}, seams.following}};
}

/// Time, tasks and heartbeat of the radio: the ones of the board.
// uses-cert: stamp GOLD B836-A3AD-2565-746B
radio_shell::RadioSystemSeams radioSystemOf(Board& board)
{
    RadioSide& radio = board.services.radio;
    Link& link = board.base.link;
    return radio_shell::RadioSystemSeams{
        .timer = board.seams.time.clock,
        .uptime = link.clock,
        .ticks = radio.seams.ticks,
        .signals = radio.seams.signals,
        .monitor = link.monitor,
        .tasking = {link.tasks, board.supervision.run},
        .use = radio.use};
}

}  // namespace

// uses-cert: stamp GOLD 786A-9842-76B4-B976
void startRadio(Board& board)
{
    RadioSide& radio = board.services.radio;
    radio.stack.emplace(radioBoardOf(radio, board.base.platform),
                        radioSystemOf(board));
    static_cast<void>(radio.stack->start());
    radio.tuner.attach(radio.stack->tuner());
    board.web.members.radio.bind(radio.stack->health());
}

}  // namespace firmware
