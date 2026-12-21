#include "AIAutoLayout/Validation.hpp"

#include <algorithm>
#include <cmath>
#include <unordered_set>
#include <utility>

namespace aiauto {
namespace {

void addIssue(ValidationResult& result, char const* code, std::string message,
              std::string const& variant = {}, std::string const& item = {}) {
    result.valid = false;
    result.issues.push_back({code, std::move(message), variant, item});
}

bool validMode(GameMode value) {
    switch (value) {
        case GameMode::Cube: case GameMode::Ship: case GameMode::Wave:
        case GameMode::Ball: case GameMode::UFO: case GameMode::Robot:
        case GameMode::Spider: case GameMode::Mixed: return true;
    }
    return false;
}

bool validKind(GameplayObjectKind value) {
    switch (value) {
        case GameplayObjectKind::Block: case GameplayObjectKind::Platform:
        case GameplayObjectKind::Spike: case GameplayObjectKind::Portal:
        case GameplayObjectKind::Orb: case GameplayObjectKind::Pad: return true;
    }
    return false;
}

bool validDifficulty(Difficulty value) {
    switch (value) {
        case Difficulty::Easy: case Difficulty::Normal: case Difficulty::Hard:
        case Difficulty::Harder: case Difficulty::Insane:
        case Difficulty::EasyDemon: case Difficulty::MediumDemon:
        case Difficulty::HardDemon: case Difficulty::InsaneDemon:
        case Difficulty::ExtremeDemon: return true;
    }
    return false;
}

bool validMarkers(std::vector<std::int64_t> const& markers, std::int64_t duration) {
    std::int64_t previous = -1;
    for (auto marker : markers) {
        if (marker < 0 || marker > duration || marker <= previous) return false;
        previous = marker;
    }
    return true;
}

void validateOne(LayoutDocument const& layout, ValidationResult& result) {
    auto const& variant = layout.variantId;
    if (layout.schema != "gd-gameplay-layout-v1")
        addIssue(result, "schema.invalid", "Unsupported layout schema.", variant);
    if (variant.empty())
        addIssue(result, "variant.id.empty", "Variant ID must not be empty.", variant);
    if (layout.title.empty())
        addIssue(result, "title.empty", "Layout title must not be empty.", variant);
    if (layout.durationMs < 1000 || layout.durationMs > 600000)
        addIssue(result, "duration.range", "Duration must be between 1 and 600 seconds.", variant);
    if (!validDifficulty(layout.difficulty))
        addIssue(result, "difficulty.invalid", "Difficulty value is not supported.", variant);

    if (layout.sections.empty()) {
        addIssue(result, "sections.empty", "A complete layout needs at least one section.", variant);
    }

    std::unordered_set<std::string> sectionIds;
    std::int64_t previousEnd = 0;
    for (std::size_t i = 0; i < layout.sections.size(); ++i) {
        auto const& section = layout.sections[i];
        if (section.id.empty() || !sectionIds.insert(section.id).second)
            addIssue(result, "section.id", "Section IDs must be non-empty and unique.", variant, section.id);
        if (section.startMs < 0 || section.endMs <= section.startMs ||
            section.endMs > layout.durationMs || (i > 0 && section.startMs != previousEnd))
            addIssue(result, "section.range", "Sections must be ordered, non-overlapping and inside the layout duration.", variant, section.id);
        if (!validMode(section.mode))
            addIssue(result, "section.mode", "Section uses an unsupported game mode.", variant, section.id);
        if (!std::isfinite(section.intensity) || section.intensity < 0.0 || section.intensity > 1.0)
            addIssue(result, "section.intensity", "Section intensity must be finite and between 0 and 1.", variant, section.id);
        previousEnd = section.endMs;
    }
    if (!layout.sections.empty()) {
        if (layout.sections.front().startMs != 0 || layout.sections.back().endMs != layout.durationMs)
            addIssue(result, "sections.coverage", "Sections must cover the full layout duration.", variant);
    }

    if (layout.objects.empty() || layout.objects.size() > 2500)
        addIssue(result, "objects.count", "A gameplay layout must contain between 1 and 2500 gameplay objects.", variant);

    std::unordered_set<std::string> objectIds;
    std::vector<GameplayObject const*> timeline;
    timeline.reserve(layout.objects.size());
    for (auto const& object : layout.objects) {
        timeline.push_back(&object);
        if (object.id.empty() || !objectIds.insert(object.id).second)
            addIssue(result, "object.id", "Object IDs must be non-empty and unique within a layout.", variant, object.id);
        if (!validKind(object.kind))
            addIssue(result, "object.kind", "Object kind is not supported.", variant, object.id);
        if (object.editorObjectId <= 0)
            addIssue(result, "object.editor-id", "Geometry Dash editor object ID must be positive.", variant, object.id);
        if (!std::isfinite(object.x) || !std::isfinite(object.y) ||
            object.x < -10000.0 || object.x > 100000.0 ||
            object.y < -10000.0 || object.y > 100000.0)
            addIssue(result, "object.position", "Object coordinates must be finite and within supported editor bounds.", variant, object.id);
        if (object.timeMs < 0 || object.timeMs > layout.durationMs)
            addIssue(result, "object.time", "Object timestamp is outside the layout duration.", variant, object.id);
        if (!std::isfinite(object.rotationDegrees) || std::abs(object.rotationDegrees) > 36000.0)
            addIssue(result, "object.rotation", "Object rotation must be finite and within supported bounds.", variant, object.id);
        if (!std::isfinite(object.scale) || object.scale < 0.1 || object.scale > 4.0)
            addIssue(result, "object.scale", "Object scale must be between 0.1 and 4.", variant, object.id);

        auto section = std::find_if(layout.sections.begin(), layout.sections.end(),
            [&](GameplaySection const& candidate) { return candidate.id == object.sectionId; });
        if (section == layout.sections.end()) {
            addIssue(result, "object.section.missing", "Object references a section that does not exist.", variant, object.id);
        } else if (object.timeMs < section->startMs || object.timeMs > section->endMs) {
            addIssue(result, "object.section.time", "Object timestamp is outside its referenced section.", variant, object.id);
        }
    }

    std::sort(timeline.begin(), timeline.end(), [](auto a, auto b) { return a->timeMs < b->timeMs; });
    double previousX = -1.0;
    for (auto object : timeline) {
        if (object->x < previousX)
            addIssue(result, "object.timeline.order", "Object X positions must not move backwards as gameplay time advances.", variant, object->id);
        previousX = object->x;
    }

    if (layout.sync.bpm && (!std::isfinite(*layout.sync.bpm) || *layout.sync.bpm < 20.0 || *layout.sync.bpm > 400.0))
        addIssue(result, "sync.bpm", "BPM must be finite and between 20 and 400.", variant);
    if (layout.sync.beatOffsetMs < -layout.durationMs || layout.sync.beatOffsetMs > layout.durationMs)
        addIssue(result, "sync.offset", "Beat offset is outside the supported range.", variant);
    if (!validMarkers(layout.sync.beatMarkersMs, layout.durationMs))
        addIssue(result, "sync.beats", "Beat markers must be strictly increasing and inside the layout duration.", variant);
    if (!validMarkers(layout.sync.halfBeatMarkersMs, layout.durationMs))
        addIssue(result, "sync.halfbeats", "Half-beat markers must be strictly increasing and inside the layout duration.", variant);
    if (!validMarkers(layout.sync.dropMarkersMs, layout.durationMs))
        addIssue(result, "sync.drops", "Drop markers must be strictly increasing and inside the layout duration.", variant);
    if (!validMarkers(layout.sync.pauseMarkersMs, layout.durationMs))
        addIssue(result, "sync.pauses", "Pause markers must be strictly increasing and inside the layout duration.", variant);
}

} // namespace

ValidationResult validateLayoutSet(LayoutSet const& layouts) {
    ValidationResult result;
    if (layouts.requestId.empty())
        addIssue(result, "request.id.empty", "Generation request ID must not be empty.");
    if (layouts.variants.size() != 3)
        addIssue(result, "variants.count", "A generation response must contain exactly three complete layout variants.");

    std::unordered_set<std::string> variantIds;
    for (auto const& layout : layouts.variants) {
        if (!layout.variantId.empty() && !variantIds.insert(layout.variantId).second)
            addIssue(result, "variant.id.duplicate", "Variant IDs must be unique.", layout.variantId);
        validateOne(layout, result);
    }
    return result;
}

} // namespace aiauto
