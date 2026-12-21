#include "AIAutoLayout/LayoutJson.hpp"

#include <cmath>
#include <string_view>
#include <utility>

namespace aiauto {
namespace {
std::string str(matjson::Value const& v, std::string_view key) {
    return v.contains(key) ? v[key].asString().unwrapOr("") : "";
}
std::int64_t integer(matjson::Value const& v, std::string_view key, std::int64_t fallback = 0) {
    return v.contains(key) ? v[key].asInt().unwrapOr(fallback) : fallback;
}
double number(matjson::Value const& v, std::string_view key, double fallback = 0.0) {
    return v.contains(key) ? v[key].asDouble().unwrapOr(fallback) : fallback;
}
bool isArray(matjson::Value const& v, std::string_view key) {
    return v.contains(key) && v[key].isArray();
}
bool mode(std::string const& s, GameMode& out) {
    if (s == "Cube") out = GameMode::Cube;
    else if (s == "Ship") out = GameMode::Ship;
    else if (s == "Wave") out = GameMode::Wave;
    else if (s == "Ball") out = GameMode::Ball;
    else if (s == "UFO") out = GameMode::UFO;
    else if (s == "Robot") out = GameMode::Robot;
    else if (s == "Spider") out = GameMode::Spider;
    else if (s == "Mixed") out = GameMode::Mixed;
    else return false;
    return true;
}
bool kind(std::string const& s, GameplayObjectKind& out) {
    if (s == "Block") out = GameplayObjectKind::Block;
    else if (s == "Platform") out = GameplayObjectKind::Platform;
    else if (s == "Spike") out = GameplayObjectKind::Spike;
    else if (s == "Portal") out = GameplayObjectKind::Portal;
    else if (s == "Orb") out = GameplayObjectKind::Orb;
    else if (s == "Pad") out = GameplayObjectKind::Pad;
    else return false;
    return true;
}
bool difficulty(std::string const& s, Difficulty& out) {
    if (s == "Easy") out = Difficulty::Easy;
    else if (s == "Normal") out = Difficulty::Normal;
    else if (s == "Hard") out = Difficulty::Hard;
    else if (s == "Harder") out = Difficulty::Harder;
    else if (s == "Insane") out = Difficulty::Insane;
    else if (s == "EasyDemon") out = Difficulty::EasyDemon;
    else if (s == "MediumDemon") out = Difficulty::MediumDemon;
    else if (s == "HardDemon") out = Difficulty::HardDemon;
    else if (s == "InsaneDemon") out = Difficulty::InsaneDemon;
    else if (s == "ExtremeDemon") out = Difficulty::ExtremeDemon;
    else return false;
    return true;
}
}

LayoutParseResult parseLayoutSet(matjson::Value const& value) {
    LayoutParseResult result;
    if (!value.isObject() || !isArray(value, "variants")) {
        result.error = "La respuesta no contiene una lista de variantes.";
        return result;
    }
    result.layouts.requestId = str(value, "request_id");
    for (auto const& raw : value["variants"]) {
        if (!raw.isObject() || !isArray(raw, "sections") || !isArray(raw, "objects")) {
            result.error = "Una variante no contiene secciones y objetos válidos.";
            return result;
        }
        LayoutDocument layout;
        layout.schema = str(raw, "schema");
        layout.variantId = str(raw, "variant_id");
        layout.title = str(raw, "title");
        layout.durationMs = integer(raw, "duration_ms");
        if (!difficulty(str(raw, "difficulty"), layout.difficulty)) {
            result.error = "La IA devolvió una dificultad desconocida.";
            return result;
        }

        for (auto const& rawSection : raw["sections"]) {
            GameplaySection section;
            section.id = str(rawSection, "id");
            section.startMs = integer(rawSection, "start_ms");
            section.endMs = integer(rawSection, "end_ms");
            section.intensity = number(rawSection, "intensity", -1.0);
            if (!mode(str(rawSection, "mode"), section.mode)) {
                result.error = "La IA devolvió un modo de juego desconocido.";
                return result;
            }
            layout.sections.push_back(std::move(section));
        }

        for (auto const& rawObject : raw["objects"]) {
            GameplayObject object;
            object.id = str(rawObject, "id");
            object.editorObjectId = static_cast<int>(integer(rawObject, "editor_object_id"));
            object.x = number(rawObject, "x", NAN);
            object.y = number(rawObject, "y", NAN);
            object.timeMs = integer(rawObject, "time_ms", -1);
            object.sectionId = str(rawObject, "section_id");
            object.rotationDegrees = number(rawObject, "rotation_degrees");
            object.scale = number(rawObject, "scale", 1.0);
            if (!kind(str(rawObject, "kind"), object.kind)) {
                result.error = "La IA devolvió un tipo de objeto desconocido.";
                return result;
            }
            layout.objects.push_back(std::move(object));
        }

        if (raw.contains("sync") && raw["sync"].isObject()) {
            auto const& sync = raw["sync"];
            if (sync.contains("bpm") && sync["bpm"].isNumber()) layout.sync.bpm = number(sync, "bpm");
            layout.sync.beatOffsetMs = integer(sync, "beat_offset_ms");
            for (auto const& marker : sync["beat_markers_ms"]) layout.sync.beatMarkersMs.push_back(marker.asInt().unwrapOr(-1));
            for (auto const& marker : sync["half_beat_markers_ms"]) layout.sync.halfBeatMarkersMs.push_back(marker.asInt().unwrapOr(-1));
            for (auto const& marker : sync["drop_markers_ms"]) layout.sync.dropMarkersMs.push_back(marker.asInt().unwrapOr(-1));
            for (auto const& marker : sync["pause_markers_ms"]) layout.sync.pauseMarkersMs.push_back(marker.asInt().unwrapOr(-1));
        }
        result.layouts.variants.push_back(std::move(layout));
    }
    result.valid = true;
    return result;
}
}
