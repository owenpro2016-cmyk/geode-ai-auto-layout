#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace aiauto {

enum class GameMode {
    Cube,
    Ship,
    Wave,
    Ball,
    UFO,
    Robot,
    Spider,
    Mixed
};

enum class GameplayObjectKind {
    Block,
    Platform,
    Spike,
    Portal,
    Orb,
    Pad
};

enum class Difficulty {
    Easy,
    Normal,
    Hard,
    Harder,
    Insane,
    EasyDemon,
    MediumDemon,
    HardDemon,
    InsaneDemon,
    ExtremeDemon
};

struct MusicSync {
    std::optional<double> bpm;
    std::int64_t beatOffsetMs = 0;
    std::vector<std::int64_t> beatMarkersMs;
    std::vector<std::int64_t> halfBeatMarkersMs;
    std::vector<std::int64_t> dropMarkersMs;
    std::vector<std::int64_t> pauseMarkersMs;
};

struct GameplaySection {
    std::string id;
    std::int64_t startMs = 0;
    std::int64_t endMs = 0;
    GameMode mode = GameMode::Cube;
    double intensity = 1.0;
};

struct GameplayObject {
    std::string id;
    GameplayObjectKind kind = GameplayObjectKind::Block;
    std::int64_t x = 0;
    std::int64_t y = 0;
    std::int64_t timeMs = 0;
    std::string sectionId;
    double rotationDegrees = 0.0;
    double scale = 1.0;
};

struct LayoutDocument {
    std::string schema = "gd-gameplay-layout-v1";
    std::string variantId;
    std::string title;
    std::int64_t durationMs = 60000;
    Difficulty difficulty = Difficulty::Insane;
    std::vector<GameplaySection> sections;
    std::vector<GameplayObject> objects;
    MusicSync sync;
};

struct LayoutSet {
    std::string requestId;
    std::vector<LayoutDocument> variants;
};

} // namespace aiauto
