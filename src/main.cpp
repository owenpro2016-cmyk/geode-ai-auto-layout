#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>

using namespace geode::prelude;

namespace {
    void showDevelopmentNotice() {
        FLAlertLayer::create(
            "AI Auto Layout",
            "The generator is being built in stages. The first five versions are foundation work; AI generation is planned for version 0.6. Please do not test or install development builds before 0.6.",
            "OK"
        )->show();
    }
}

class $modify(AIAutoLayoutEditor, EditorUI) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;

        auto label = CCLabelBMFont::create("AI", "bigFont.fnt");
        label->setScale(0.55f);
        auto button = CCMenuItemSpriteExtra::create(
            label, this, menu_selector(AIAutoLayoutEditor::onOpenAIGenerator)
        );

        auto menu = CCMenu::create();
        menu->addChild(button);
        menu->setPosition(CCPointZero);
        button->setPosition({34.f, 255.f});
        this->addChild(menu, 1000);
        return true;
    }

    void onOpenAIGenerator(CCObject*) {
        showDevelopmentNotice();
    }
};
