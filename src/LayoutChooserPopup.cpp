#include "AIAutoLayout/LayoutChooserPopup.hpp"
#include "AIAutoLayout/LayoutPreview.hpp"
#include "AIAutoLayout/EditorConversion.hpp"

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <algorithm>
#include <string>

using namespace geode::prelude;

namespace aiauto {
namespace {
CCMenuItemSpriteExtra* makeButton(char const* text, CCObject* target, SEL_MenuHandler selector) {
    auto label = CCLabelBMFont::create(text, "bigFont.fnt");
    label->setScale(0.38f);
    return CCMenuItemSpriteExtra::create(label, target, selector);
}
std::string difficultyName(Difficulty d) {
    switch (d) {
        case Difficulty::Easy: return "Easy";
        case Difficulty::Normal: return "Normal";
        case Difficulty::Hard: return "Hard";
        case Difficulty::Harder: return "Harder";
        case Difficulty::Insane: return "Insane";
        case Difficulty::EasyDemon: return "Easy Demon";
        case Difficulty::MediumDemon: return "Medium Demon";
        case Difficulty::HardDemon: return "Hard Demon";
        case Difficulty::InsaneDemon: return "Insane Demon";
        case Difficulty::ExtremeDemon: return "Extreme Demon";
    }
    return "Unknown";
}
}

LayoutChooserPopup* LayoutChooserPopup::create(LayoutSet const& layouts) {
    auto ret = new LayoutChooserPopup();
    if (ret && ret->init(layouts)) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool LayoutChooserPopup::init(LayoutSet const& layouts) {
    if (!geode::Popup::init(520.f, 310.f, "GJ_square01.png")) return false;
    m_layouts = layouts;
    this->setTitle("Elige tu layout");

    auto size = m_mainLayer->getContentSize();
    m_info = CCLabelBMFont::create("", "goldFont.fnt");
    m_info->setScale(0.48f);
    m_info->setPosition({size.width / 2.f, size.height - 42.f});
    m_mainLayer->addChild(m_info);

    m_controls = CCMenu::create();
    m_controls->setPosition({size.width / 2.f, 25.f});
    m_mainLayer->addChild(m_controls);

    auto prev = makeButton("< Anterior", this, menu_selector(LayoutChooserPopup::onPrevious));
    prev->setPosition({-155.f, 0.f});
    m_controls->addChild(prev);

    auto next = makeButton("Siguiente >", this, menu_selector(LayoutChooserPopup::onNext));
    next->setPosition({-35.f, 0.f});
    m_controls->addChild(next);

    m_insertButton = makeButton("Elegir e insertar", this, menu_selector(LayoutChooserPopup::onInsert));
    m_insertButton->setPosition({115.f, 0.f});
    m_controls->addChild(m_insertButton);

    this->refreshCandidate();
    return true;
}

void LayoutChooserPopup::refreshCandidate() {
    if (m_preview) {
        m_preview->removeFromParentAndCleanup(true);
        m_preview = nullptr;
    }
    if (m_index >= m_layouts.variants.size()) return;
    auto const& layout = m_layouts.variants[m_index];
    auto size = m_mainLayer->getContentSize();

    auto heading = fmt::format("{}  |  {}  |  {} objetos  |  {:.1f}s",
        layout.title, difficultyName(layout.difficulty), layout.objects.size(),
        static_cast<double>(layout.durationMs) / 1000.0);
    m_info->setString(heading.c_str());

    m_preview = createLayoutPreview(layout, 460.f, 185.f);
    if (m_preview) {
        m_preview->setPosition({(size.width - 460.f) / 2.f, 65.f});
        m_mainLayer->addChild(m_preview, 2);
        auto playhead = CCLayerColor::create(ccc4(255, 230, 40, 255), 7.f, 7.f);
        playhead->setPosition({18.f, 90.f});
        auto sweep = CCSequence::create(
            CCMoveTo::create(6.f, {442.f, 90.f}),
            CCMoveTo::create(0.01f, {18.f, 90.f}),
            nullptr
        );
        playhead->runAction(CCRepeatForever::create(sweep));
        m_preview->addChild(playhead, 1000);
    } else {
        m_info->setString("No se pudo validar el catálogo de objetos de este candidato.");
    }
    if (m_insertButton) m_insertButton->setEnabled(m_preview != nullptr);
}

void LayoutChooserPopup::onPrevious(CCObject*) {
    if (m_layouts.variants.empty()) return;
    m_index = (m_index + m_layouts.variants.size() - 1) % m_layouts.variants.size();
    refreshCandidate();
}
void LayoutChooserPopup::onNext(CCObject*) {
    if (m_layouts.variants.empty()) return;
    m_index = (m_index + 1) % m_layouts.variants.size();
    refreshCandidate();
}

void LayoutChooserPopup::onInsert(CCObject*) {
    if (m_index >= m_layouts.variants.size()) return;
    if (!m_preview) return;
    auto const& layout = m_layouts.variants[m_index];

    geode::createQuickPopup(
        "Confirmar inserción",
        fmt::format("Vas a insertar {} objetos del layout '{}'. El contenido actual no se borrará. La acción se agregará al historial de deshacer. ¿Continuar?",
            layout.objects.size(), layout.title),
        "Cancelar", "Insertar",
        [layout](FLAlertLayer*, bool confirmed) {
            if (!confirmed) return;
            auto editor = LevelEditorLayer::get();
            if (!editor || !editor->m_editorUI || editor->m_playbackMode == PlaybackMode::Playing) {
                FLAlertLayer::create("AI Auto Layout", "Abre el editor y detén la prueba antes de insertar.", "OK")->show();
                return;
            }

            std::string save;
            for (auto const& object : layout.objects) {
                save += fmt::format("1,{},2,{},3,{},6,{},32,{};",
                    object.editorObjectId, object.x, object.y, object.rotationDegrees, object.scale);
            }
            auto created = editor->createObjectsFromString(save, true, true);
            if (!created || created->count() != layout.objects.size()) {
                if (created) {
                    for (auto object : CCArrayExt<GameObject*>(created)) {
                        editor->removeObject(object, false);
                    }
                    editor->m_editorUI->updateButtons();
                    editor->m_editorUI->updateObjectInfoLabel();
                }
                FLAlertLayer::create("AI Auto Layout", "La creación no fue completa. Se retiraron los objetos parciales y se conservó el nivel anterior.", "OK")->show();
                return;
            }
            editor->addToUndoList(UndoObject::createWithArray(created, UndoCommand::Paste), false);
            editor->m_editorUI->updateButtons();
            editor->m_editorUI->updateObjectInfoLabel();
            FLAlertLayer::create("AI Auto Layout", "Layout insertado. Puedes deshacerlo con Ctrl+Z / Deshacer.", "OK")->show();
        },
        true,
        true
    );
    this->onClose(nullptr);
}
}
