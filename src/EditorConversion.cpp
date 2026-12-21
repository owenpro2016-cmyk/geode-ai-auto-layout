#include "AIAutoLayout/EditorConversion.hpp"
#include "AIAutoLayout/Validation.hpp"

#include <cmath>

namespace aiauto {

EditorConversionResult createDetachedEditorObjects(LayoutDocument const& layout) {
    EditorConversionResult result;

    LayoutSet single;
    single.requestId = "editor-conversion";
    single.variants = {layout};

    // Validate the document independently of the three-variant response envelope.
    auto validation = validateLayoutSet(single);
    for (auto const& issue : validation.issues) {
        if (issue.code != "variants.count") {
            result.errors.push_back(issue.code + ": " + issue.message);
        }
    }
    if (!result.errors.empty()) return result;

    result.objects.reserve(layout.objects.size());
    for (auto const& spec : layout.objects) {
        if (spec.editorObjectId <= 0) {
            result.errors.push_back("object " + spec.id + ": missing Geometry Dash editor object ID");
            continue;
        }

        auto object = GameObject::createWithKey(spec.editorObjectId);
        if (!object) {
            result.errors.push_back("object " + spec.id + ": Geometry Dash rejected object ID " +
                                    std::to_string(spec.editorObjectId));
            continue;
        }

        object->firstSetup();
        object->customSetup();
        object->setPosition({static_cast<float>(spec.x), static_cast<float>(spec.y)});
        object->setRotation(static_cast<float>(spec.rotationDegrees));
        object->setScale(static_cast<float>(spec.scale));

        // Ref keeps the detached object alive for preview/selection code.
        result.objects.emplace_back(object);
    }

    if (!result.errors.empty()) {
        result.objects.clear();
    }
    return result;
}

} // namespace aiauto
