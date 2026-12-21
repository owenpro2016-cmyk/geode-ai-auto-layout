#include "AIAutoLayout/Validation.hpp"

#include <cassert>
#include <limits>

using namespace aiauto;

static LayoutDocument makeLayout(char const* id) {
    LayoutDocument layout;
    layout.variantId = id;
    layout.title = id;
    layout.durationMs = 10000;
    layout.sections.push_back({"section-1", 0, 10000, GameMode::Cube, 0.5});
    layout.objects.push_back({"object-1", GameplayObjectKind::Spike, 8, 120.5, 90.25, 500,
                               "section-1", 0.0, 1.0});
    layout.sync.bpm = 120.0;
    layout.sync.beatMarkersMs = {0, 500, 1000, 1500};
    return layout;
}

int main() {
    LayoutSet good;
    good.requestId = "test-request";
    good.variants = {makeLayout("a"), makeLayout("b"), makeLayout("c")};
    assert(validateLayoutSet(good).valid);

    auto bad = good;
    bad.variants[0].objects[0].x = std::numeric_limits<double>::quiet_NaN();
    assert(!validateLayoutSet(bad).valid);

    bad = good;
    bad.variants.pop_back();
    assert(!validateLayoutSet(bad).valid);

    bad = good;
    bad.variants[1].objects[0].sectionId = "missing";
    assert(!validateLayoutSet(bad).valid);

    bad = good;
    bad.variants[2].sync.bpm = 900.0;
    assert(!validateLayoutSet(bad).valid);

    bad = good;
    bad.variants[0].objects[0].editorObjectId = 0;
    assert(!validateLayoutSet(bad).valid);

    return 0;
}
