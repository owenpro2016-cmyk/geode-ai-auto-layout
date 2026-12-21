#include "AIAutoLayout/PreviewSelection.hpp"

#include <cassert>

using namespace aiauto;

static LayoutDocument makeLayout(char const* id) {
    LayoutDocument layout;
    layout.variantId = id;
    layout.title = id;
    layout.durationMs = 10000;
    layout.sections.push_back({"section", 0, 10000, GameMode::Cube, 0.5});
    layout.objects.push_back({"object", GameplayObjectKind::Spike, 8, 100.0, 80.0, 500,
                              "section", 0.0, 1.0});
    return layout;
}

int main() {
    LayoutSet set;
    set.requestId = "preview-test";
    set.variants = {makeLayout("one"), makeLayout("two"), makeLayout("three")};

    PreviewSelection preview;
    assert(preview.load(set));
    assert(preview.candidateCount() == 3);
    assert(preview.candidate(0)->variantId == "one");
    assert(preview.candidate(1)->variantId == "two");
    assert(preview.candidate(2)->variantId == "three");
    assert(preview.selected() == nullptr);

    assert(preview.select(1));
    assert(preview.selected() != nullptr);
    assert(preview.selected()->variantId == "two");
    assert(!preview.select(3));

    auto invalid = set;
    invalid.variants.pop_back();
    assert(!preview.load(invalid));
    assert(preview.candidateCount() == 0);
    assert(preview.selected() == nullptr);

    assert(preview.load(set));
    assert(preview.selected() == nullptr);
    preview.clear();
    assert(preview.candidateCount() == 0);
    return 0;
}
