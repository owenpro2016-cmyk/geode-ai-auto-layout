#pragma once

#include "AIAutoLayout/Layout.hpp"

#include <Geode/Geode.hpp>

#include <string>
#include <vector>

namespace aiauto {

struct EditorConversionResult {
    cocos2d::CCArray* objects = nullptr;
    std::vector<std::string> errors;

    bool valid() const { return errors.empty() && objects != nullptr; }
};

// Creates detached GameObject instances only. It never adds them to an editor layer.
EditorConversionResult createDetachedEditorObjects(LayoutDocument const& layout);

} // namespace aiauto
