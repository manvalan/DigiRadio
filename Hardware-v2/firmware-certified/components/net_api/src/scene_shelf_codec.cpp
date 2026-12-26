// uses-cert: stamp-file GOLD 61CA-0ED3-899A-D1A2
/// @file
/// The scenes as the app reads and names them.

#include <cstddef>
#include <cstdint>

#include "api/json_builder.hpp"
#include "api/json_keys.hpp"
#include "api/json_reader.hpp"
#include "api/scene_shelf_codec.hpp"
#include "api/sound_v6_keys.hpp"
#include "sound_refs.hpp"

namespace api {

namespace {

/// The factory scenes, by their ids.
// uses-cert: stamp GOLD 7C1B-6649-5F4F-7EF6
JsonArrayBuilder factoryList()
{
    JsonArrayBuilder list;
    for (const auto id : words::kFactoryScenes) {
        JsonBuilder entry;
        entry.addText(keys::kId, id);
        list.addObject(entry);
    }
    return list;
}

/// The slots of the user, each used or not.
// uses-cert: stamp GOLD 29D1-B734-13A5-DA74
JsonArrayBuilder userList(const SceneShelfView& shelf)
{
    JsonArrayBuilder list;
    std::uint64_t slot = dsp::mixer::UserSceneSlotRange::kMin;
    for (const SlotUse use : shelf.user) {
        JsonBuilder entry;
        entry.addUnsigned(keys::kSlot, slot++);
        entry.addBool(keys::kUsed, {use == SlotUse::Used});
        list.addObject(entry);
    }
    return list;
}

/// The scene a body names.
// uses-cert: stamp GOLD 2950-8277-3022-B68D
Parsed<dsp::mixer::SceneId> sceneOf(const JsonObject& body)
{
    return refOf<dsp::mixer::FactoryScene, dsp::mixer::UserSceneSlotRange>(
        body, {words::kFactoryScenes, SoundRefusal::UnknownScene});
}

/// The slot a save or a delete names.
// uses-cert: stamp GOLD 4E1C-AF74-AA3C-BDA6
Parsed<dsp::mixer::UserSceneSlot> writableSceneOf(const JsonObject& body)
{
    return writableSlotOf<dsp::mixer::UserSceneSlotRange>(
        body, SoundRefusal::UnknownScene);
}

}  // namespace

// uses-cert: stamp GOLD F739-0C90-AF9C-6FBF
std::string serializeSceneShelf(const SceneShelfView& shelf)
{
    JsonBuilder body;
    body.addObject(keys::kActive, refBody(shelf.active, words::kFactoryScenes));
    body.addArray(keys::kFactory, factoryList());
    body.addArray(keys::kUser, userList(shelf));
    return body.str();
}

// uses-cert: stamp GOLD E400-F02C-1DC1-C6E4
Parsed<dsp::mixer::SceneId> parseSceneRecall(std::string_view body)
{
    return asBody(JsonReader::parse(body)).and_then(sceneOf);
}

// uses-cert: stamp GOLD E87D-5B3D-C8FC-E8D9
Parsed<dsp::mixer::UserSceneSlot> parseSceneSlot(std::string_view body)
{
    return asBody(JsonReader::parse(body)).and_then(writableSceneOf);
}

}  // namespace api
