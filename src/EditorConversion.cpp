#include "AIAutoLayout/EditorConversion.hpp"
#include "AIAutoLayout/Validation.hpp"

#include <cmath>

namespace aiauto {
namespace {
bool objectMatchesKind(GameObject* object, GameplayObjectKind kind) {
    auto type = object->m_objectType;
    switch (kind) {
        case GameplayObjectKind::Block:
            return type == GameObjectType::Solid || type == GameObjectType::Breakable || type == GameObjectType::Slope;
        case GameplayObjectKind::Platform:
            return type == GameObjectType::Solid || type == GameObjectType::Breakable;
        case GameplayObjectKind::Spike:
            return type == GameObjectType::Hazard || type == GameObjectType::AnimatedHazard;
        case GameplayObjectKind::Portal:
            return type == GameObjectType::InverseGravityPortal || type == GameObjectType::NormalGravityPortal ||
                type == GameObjectType::ShipPortal || type == GameObjectType::CubePortal ||
                type == GameObjectType::InverseMirrorPortal || type == GameObjectType::NormalMirrorPortal ||
                type == GameObjectType::BallPortal || type == GameObjectType::RegularSizePortal ||
                type == GameObjectType::MiniSizePortal || type == GameObjectType::UfoPortal ||
                type == GameObjectType::DualPortal || type == GameObjectType::SoloPortal ||
                type == GameObjectType::WavePortal || type == GameObjectType::RobotPortal ||
                type == GameObjectType::TeleportPortal || type == GameObjectType::SpiderPortal ||
                type == GameObjectType::SwingPortal || type == GameObjectType::GravityTogglePortal;
        case GameplayObjectKind::Orb:
            return type == GameObjectType::YellowJumpRing || type == GameObjectType::PinkJumpRing ||
                type == GameObjectType::GravityRing || type == GameObjectType::GreenRing ||
                type == GameObjectType::DropRing || type == GameObjectType::RedJumpRing ||
                type == GameObjectType::CustomRing || type == GameObjectType::DashRing ||
                type == GameObjectType::GravityDashRing || type == GameObjectType::SpiderOrb ||
                type == GameObjectType::TeleportOrb;
        case GameplayObjectKind::Pad:
            return type == GameObjectType::YellowJumpPad || type == GameObjectType::PinkJumpPad ||
                type == GameObjectType::GravityPad || type == GameObjectType::RedJumpPad ||
                type == GameObjectType::SpiderPad;
    }
    return false;
}
}

EditorConversionResult createDetachedEditorObjects(LayoutDocument const& layout) {
    EditorConversionResult result;
    result.objects = cocos2d::CCArray::create();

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
        if (!objectMatchesKind(object, spec.kind)) {
            result.errors.push_back("object " + spec.id + ": editor object ID does not match its gameplay category");
            object->release();
            continue;
        }
        object->setPosition({static_cast<float>(spec.x), static_cast<float>(spec.y)});
        object->setRotation(static_cast<float>(spec.rotationDegrees));
        object->setScale(static_cast<float>(spec.scale));

        // Ref keeps the detached object alive for preview/selection code.
        result.objects->addObject(object);
    }

    if (!result.errors.empty()) {
        result.objects->removeAllObjects();
    }
    return result;
}

} // namespace aiauto
