#include "AIAutoLayout/LayoutPreview.hpp"
#include "AIAutoLayout/EditorConversion.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace aiauto {

cocos2d::CCNode* createLayoutPreview(LayoutDocument const& layout,
                                     float width, float height) {
    if (width <= 0.f || height <= 0.f) return nullptr;

    auto conversion = createDetachedEditorObjects(layout);
    if (!conversion.valid()) return nullptr;

    double minX = std::numeric_limits<double>::max();
    double minY = std::numeric_limits<double>::max();
    double maxX = std::numeric_limits<double>::lowest();
    double maxY = std::numeric_limits<double>::lowest();

    for (auto const& spec : layout.objects) {
        minX = std::min(minX, spec.x);
        minY = std::min(minY, spec.y);
        maxX = std::max(maxX, spec.x);
        maxY = std::max(maxY, spec.y);
    }

    constexpr float margin = 18.f;
    double spanX = std::max(1.0, maxX - minX);
    double spanY = std::max(1.0, maxY - minY);
    float scaleX = (width - margin * 2.f) / static_cast<float>(spanX);
    float scaleY = (height - margin * 2.f) / static_cast<float>(spanY);
    float previewScale = std::max(0.01f, std::min(scaleX, scaleY));

    auto root = cocos2d::CCNode::create();
    if (!root) return nullptr;
    root->setContentSize({width, height});

    for (std::size_t i = 0; i < layout.objects.size(); ++i) {
        auto object = static_cast<GameObject*>(conversion.objects->objectAtIndex(i));
        auto const& spec = layout.objects[i];
        float x = margin + static_cast<float>(spec.x - minX) * previewScale;
        float y = margin + static_cast<float>(spec.y - minY) * previewScale;
        object->setPosition({x, y});
        object->setScale(static_cast<float>(spec.scale) * previewScale);
        root->addChild(object);
    }

    return root;
}

} // namespace aiauto
