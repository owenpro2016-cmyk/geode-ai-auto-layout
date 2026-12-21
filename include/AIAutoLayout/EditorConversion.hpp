#pragma once

#include "AIAutoLayout/Layout.hpp"

#include <Geode/Geode.hpp>

#include <string>
#include <vector>

namespace aiauto {

struct EditorConversionResult {
    std::vector<geode::Ref<GameObject>> objects;
    std::vector<std::string> errors;

    bool valid() const { return errors.empty() && !objects.empty(); }
};

// Creates detached GameObject instances only. It never adds them to an editor layer.
EditorConversionResult createDetachedEditorObjects(LayoutDocument const& layout);

} // namespace aiauto
