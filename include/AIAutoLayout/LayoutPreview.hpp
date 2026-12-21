#pragma once

#include "AIAutoLayout/Layout.hpp"

#include <Geode/Geode.hpp>

namespace aiauto {

// Builds a visual-only Cocos node from one validated candidate.
// The returned node is detached from LevelEditorLayer and the active level.
cocos2d::CCNode* createLayoutPreview(LayoutDocument const& layout,
                                     float width, float height);

} // namespace aiauto
