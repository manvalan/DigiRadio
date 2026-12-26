// uses-cert: stamp-file GOLD 4C8E-EE9E-238E-2320
/// @file
/// A stand-in for the program: the last value written to each target of the
/// steps of a change of scene.
#pragma once

#include <array>
#include <utility>
#include <variant>

#include "scene_bench.hpp"

namespace dsp::test {

/// What the program holds for one output.
// uses-cert: stamp GOLD 6A99-D09F-0FE1-4230
struct SimulatedOutput {
    /// Its gain.
    ChannelGain level;
    /// Its mute.
    MuteState mute;
    /// Its cross gains.
    mixer::StereoCross cross;
    /// Its power.
    mixer::OutputPower power;

    /// Same values.
    [[nodiscard]] bool operator==(const SimulatedOutput&) const = default;
};

/// What the program holds.
// uses-cert: stamp GOLD D2D7-73BD-9105-D0F9
struct SimulatedProgram {
    /// The room in force.
    mixer::Headroom headroom;
    /// In the order of MixerInput.
    std::array<InputStrip, kMixerStripCount> inputs;
    /// In the order of MixerOutput.
    std::array<SimulatedOutput, kMixerStripCount> outputs;

    /// Same values everywhere.
    [[nodiscard]] bool operator==(const SimulatedProgram&) const = default;
};

/// What the program holds for that strip.
// uses-cert: stamp GOLD 0645-93C4-D1DA-6E44
inline SimulatedOutput outputOf(const OutputStrip& strip)
{
    return {strip.level, strip.mute, mixer::crossOf(strip.routing),
            strip.power};
}

/// The program while it plays that scene under that boost.
// uses-cert: stamp GOLD DF3A-F346-270E-4E42
inline SimulatedProgram programOf(const MixScene& scene,
                                  mixer::EqBoost boost)
{
    const auto& outputs = scene.parts().outputs;
    return {mixer::headroomFor(scene.openInputs(), boost),
            scene.parts().inputs,
            {outputOf(outputs[0]), outputOf(outputs[1]),
             outputOf(outputs[2])}};
}

/// The input of the program that step writes.
// uses-cert: stamp GOLD B026-59F7-0616-50E1
inline InputStrip& at(SimulatedProgram& program, MixerInput input)
{
    return program.inputs[std::to_underlying(input)];
}

/// The output of the program that step writes.
// uses-cert: stamp GOLD 5A23-4837-F7CB-CD88
inline SimulatedOutput& at(SimulatedProgram& program, MixerOutput output)
{
    return program.outputs[std::to_underlying(output)];
}

/// Writes the room.
// uses-cert: stamp GOLD 5110-9DCB-F4E5-1690
inline void take(SimulatedProgram& program,
                 const mixer::scene::WriteHeadroom& step)
{
    program.headroom = step.headroom;
}

/// Writes the gain of an input.
// uses-cert: stamp GOLD 9B71-E06C-C52D-76F7
inline void take(SimulatedProgram& program,
                 const mixer::scene::WriteInputLevel& step)
{
    at(program, step.input).level = step.level;
}

/// Writes the mute of an input.
// uses-cert: stamp GOLD 391C-2E0F-22DA-E0EF
inline void take(SimulatedProgram& program,
                 const mixer::scene::WriteInputMute& step)
{
    at(program, step.input).mute = step.mute;
}

/// Writes the gain of an output.
// uses-cert: stamp GOLD 244D-746A-768A-58B7
inline void take(SimulatedProgram& program,
                 const mixer::scene::WriteOutputLevel& step)
{
    at(program, step.output).level = step.level;
}

/// Writes the mute of an output.
// uses-cert: stamp GOLD 41AB-59DA-59E3-C1F2
inline void take(SimulatedProgram& program,
                 const mixer::scene::WriteOutputMute& step)
{
    at(program, step.output).mute = step.mute;
}

/// Writes the cross gains of an output.
// uses-cert: stamp GOLD 915B-175B-D394-B539
inline void take(SimulatedProgram& program,
                 const mixer::scene::WriteOutputRouting& step)
{
    at(program, step.output).cross = step.cross;
}

/// Switches the power of an output.
// uses-cert: stamp GOLD 00E6-0180-DA6B-DF75
inline void take(SimulatedProgram& program,
                 const mixer::scene::SwitchOutputPower& step)
{
    at(program, step.output).power = step.power;
}

/// Writes one step.
// uses-cert: stamp GOLD AA1A-133F-B72B-D935
inline void write(SimulatedProgram& program,
                  const mixer::scene::SceneStep& step)
{
    std::visit([&program](const auto& wanted) { take(program, wanted); },
               step);
}

/// Whether the room in force is enough for the inputs now open, under that
/// boost.
// uses-cert: stamp GOLD E6A3-6DAE-0C8A-F7BB
inline bool hasRoom(const SimulatedProgram& program, mixer::EqBoost boost)
{
    const MixScene now =
        MixScene::make({program.inputs, radioScene().parts().outputs})
            .value();
    return program.headroom <=
           mixer::headroomFor(now.openInputs(), boost);
}

}  // namespace dsp::test
