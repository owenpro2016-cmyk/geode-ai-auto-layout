#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/utils/web.hpp>
#include <Geode/utils/file.hpp>
#include <Geode/utils/base64.hpp>
#include <Geode/ui/BasedButtonSprite.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <functional>

#include "AIAutoLayout/LayoutJson.hpp"
#include "AIAutoLayout/LayoutChooserPopup.hpp"
#include "AIAutoLayout/Validation.hpp"

#include <cmath>
#include <cstdint>
#include <random>
#include <span>
#include <string>

using namespace geode::prelude;


class AIGeneratorPopup : public geode::Popup {
public:
    using GenerateCallback = std::function<void(std::string const&, std::string const&)>;

    static AIGeneratorPopup* create(
        std::string const& prompt,
        std::string const& mode,
        GenerateCallback callback
    ) {
        auto ret = new AIGeneratorPopup();
        if (ret && ret->init(prompt, mode, std::move(callback))) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

protected:
    bool init(
        std::string const& prompt,
        std::string const& mode,
        GenerateCallback callback
    ) {
        if (!geode::Popup::init(430.f, 285.f, "GJ_square01.png")) return false;
        m_callback = std::move(callback);
        m_mode = mode.empty() ? "Mixed" : mode;
        this->setTitle("AI Auto Layout");

        auto size = m_mainLayer->getContentSize();

        auto subtitle = CCLabelBMFont::create(
            "Describe el layout que quieres crear", "bigFont.fnt"
        );
        subtitle->setScale(0.43f);
        subtitle->setColor(ccc3(205, 190, 255));
        subtitle->setPosition({size.width / 2.f, size.height - 55.f});
        m_mainLayer->addChild(subtitle);

        auto promptLabel = CCLabelBMFont::create(
            "¿Qué quieres que construya la IA?", "goldFont.fnt"
        );
        promptLabel->setScale(0.48f);
        promptLabel->setPosition({size.width / 2.f, size.height - 82.f});
        m_mainLayer->addChild(promptLabel);

        m_promptInput = geode::TextInput::createMultiline(
            {370.f, 76.f},
            "Ej: Un layout de Wave con cambios de velocidad y sincronización...",
            "chatFont.fnt"
        );
        if (!m_promptInput) return false;
        m_promptInput->setPosition({size.width / 2.f, size.height - 137.f});
        m_promptInput->setFontScale(0.55f);
        m_promptInput->setMaxCharCount(1200);
        m_promptInput->setCommonFilter(geode::CommonFilter::Text);
        m_promptInput->setWrap(true);
        m_promptInput->setString(prompt);
        m_mainLayer->addChild(m_promptInput, 5);

        m_modeLabel = CCLabelBMFont::create("", "bigFont.fnt");
        m_modeLabel->setScale(0.42f);
        m_modeLabel->setColor(ccc3(190, 170, 255));
        m_modeLabel->setPosition({size.width / 2.f, 91.f});
        m_mainLayer->addChild(m_modeLabel);
        this->refreshModeLabel();

        auto modes = CCMenu::create();
        modes->setPosition({size.width / 2.f, 61.f});
        m_mainLayer->addChild(modes);

        char const* modeNames[] = {"Cube", "Ship", "Wave", "Mixed"};
        for (int i = 0; i < 4; ++i) {
            auto sprite = ButtonSprite::create(
                modeNames[i], "bigFont.fnt", "GJ_button_04.png", 0.62f
            );
            auto item = CCMenuItemSpriteExtra::create(
                sprite, this, menu_selector(AIGeneratorPopup::onMode)
            );
            item->setTag(i);
            item->setPosition({-126.f + i * 84.f, 0.f});
            modes->addChild(item);
        }

        auto actions = CCMenu::create();
        actions->setPosition({size.width / 2.f, 24.f});
        m_mainLayer->addChild(actions);

        auto generateSprite = ButtonSprite::create(
            "Generar 3 layouts", "bigFont.fnt", "GJ_button_01.png", 0.85f
        );
        auto generate = CCMenuItemSpriteExtra::create(
            generateSprite, this, menu_selector(AIGeneratorPopup::onGenerate)
        );
        actions->addChild(generate);

        return true;
    }

    void refreshModeLabel() {
        auto text = fmt::format("Modo de juego: {}", m_mode);
        m_modeLabel->setString(text.c_str());
    }

    void onMode(CCObject* sender) {
        auto tag = static_cast<CCNode*>(sender)->getTag();
        static constexpr char const* modes[] = {"Cube", "Ship", "Wave", "Mixed"};
        if (tag < 0 || tag > 3) return;
        m_mode = modes[tag];
        this->refreshModeLabel();
    }

    void onGenerate(CCObject*) {
        auto prompt = m_promptInput ? m_promptInput->getString() : "";
        if (prompt.empty()) {
            FLAlertLayer::create(
                "AI Auto Layout",
                "Escribe una descripción antes de generar.",
                "OK"
            )->show();
            return;
        }
        if (prompt.size() > 1200) {
            FLAlertLayer::create(
                "AI Auto Layout",
                "La descripción no puede superar los 1200 caracteres.",
                "OK"
            )->show();
            return;
        }
        auto callback = m_callback;
        auto mode = m_mode;
        this->onClose(nullptr);
        if (callback) callback(prompt, mode);
    }

private:
    geode::TextInput* m_promptInput = nullptr;
    CCLabelBMFont* m_modeLabel = nullptr;
    std::string m_mode = "Mixed";
    GenerateCallback m_callback;
};

namespace {
    constexpr char kDailyLimitMessage[] =
        "Tu límite diario de layouts se ha acabado. Espera al día siguiente.";
    constexpr char kDefaultEndpoint[] =
        "https://ai-auto-layout-api.owenpro2016.workers.dev";

    std::string getInstallationId() {
        auto mod = Mod::get();
        auto id = mod->getSavedValue<std::string>("installation-id", "");
        if (id.size() >= 16) return id;

        std::random_device random;
        static constexpr char digits[] = "0123456789abcdef";
        id.clear();
        for (int i = 0; i < 32; ++i) id += digits[random() % 16];
        mod->setSavedValue("installation-id", id);
        return id;
    }

    void showMessage(char const* title, std::string const& message) {
        FLAlertLayer::create(title, message, "OK")->show();
    }

    void startGeneration(std::string const& prompt, std::string const& mode) {
        auto mod = Mod::get();
        auto endpoint = mod->getSettingValue<std::string>("api-endpoint");
        if (endpoint.empty()) endpoint = kDefaultEndpoint;
        while (!endpoint.empty() && endpoint.back() == '/') endpoint.pop_back();
        if (endpoint.rfind("https://", 0) != 0) {
            showMessage("AI Auto Layout", "La URL del servidor debe comenzar con https://. Se puede corregir en los ajustes del mod.");
            return;
        }

        if (prompt.empty() || prompt.size() > 1200) {
            showMessage("AI Auto Layout", "La descripción debe tener entre 1 y 1200 caracteres.");
            return;
        }

        matjson::Value body = matjson::Value::object();
        body["client_id"] = getInstallationId();
        body["prompt"] = prompt;
        body["difficulty"] = mod->getSettingValue<std::string>("difficulty");
        body["mode"] = mode;
        body["duration_seconds"] = mod->getSettingValue<int>("duration-seconds");
        auto bpm = mod->getSettingValue<int>("music-bpm");
        if (bpm >= 20 && bpm <= 400) {
            auto music = matjson::Value::object();
            auto offset = mod->getSettingValue<int>("music-offset-ms");
            auto durationMs = mod->getSettingValue<int>("duration-seconds") * 1000;
            music["bpm"] = bpm;
            music["beat_offset_ms"] = offset;
            music["beat_markers_ms"] = matjson::Value::array();
            music["half_beat_markers_ms"] = matjson::Value::array();
            music["drop_markers_ms"] = matjson::Value::array();
            music["pause_markers_ms"] = matjson::Value::array();
            double beatLength = 60000.0 / static_cast<double>(bpm);
            for (int beat = 0; ; ++beat) {
                auto marker = static_cast<std::int64_t>(std::llround(offset + beat * beatLength));
                if (marker > durationMs) break;
                if (marker >= 0) music["beat_markers_ms"].push(marker);
                auto half = static_cast<std::int64_t>(std::llround(offset + (beat + 0.5) * beatLength));
                if (half >= 0 && half <= durationMs) music["half_beat_markers_ms"].push(half);
            }
            body["music"] = music;
        } else {
            body["music"] = nullptr;
        }

        auto audioPath = mod->getSavedValue<std::string>("music-file-path", "");
#if !defined(GEODE_IS_ANDROID)
        if (audioPath.empty()) {
            auto editor = LevelEditorLayer::get();
            if (editor && editor->m_level) audioPath = editor->m_level->getAudioFileName();
        }
#endif
        if (!audioPath.empty()) {
            auto audio = utils::file::readBinary(asp::fs::Path(audioPath));
            if (!audio) {
                showMessage("AI Auto Layout", "No se pudo leer el MP3 seleccionado. Vuelve a elegir el archivo.");
                return;
            }
            auto const& bytes = audio.unwrap();
            if (bytes.empty() || bytes.size() > 12 * 1024 * 1024) {
                showMessage("AI Auto Layout", "El MP3 debe pesar como máximo 12 MB.");
                return;
            }
            body["audio_mime_type"] = "audio/mpeg";
            body["audio_base64"] = utils::base64::encode(
                std::span<std::uint8_t const>(bytes.data(), bytes.size()),
                utils::base64::Base64Variant::Normal
            );
        }

        auto request = web::WebRequest();
        request.header("Content-Type", "application/json");
        request.bodyJSON(body);

        async::spawn(request.post(endpoint), [](web::WebResponse response) {
            auto parsed = response.json();
            if (!parsed) {
                showMessage("AI Auto Layout", "No se pudo leer la respuesta del servidor. Revisa la conexión e inténtalo de nuevo.");
                return;
            }

            auto value = parsed.unwrap();
            auto code = value["code"].asString().unwrapOr("");
            if (code == "DAILY_LIMIT") {
                showMessage("AI Auto Layout", kDailyLimitMessage);
                return;
            }

            if (!response.ok() || !value["ok"].asBool().unwrapOr(false)) {
                auto message = value["message"].asString().unwrapOr("El servicio de IA no está disponible ahora. Inténtalo más tarde.");
                showMessage("AI Auto Layout", message);
                return;
            }

            auto parsedLayouts = aiauto::parseLayoutSet(value["data"]);
            if (!parsedLayouts.valid) {
                showMessage("AI Auto Layout", parsedLayouts.error);
                return;
            }

            auto validation = aiauto::validateLayoutSet(parsedLayouts.layouts);
            if (!validation.valid) {
                showMessage("AI Auto Layout", "La respuesta de Gemini no pasó la validación de seguridad y estructura. No se modificó tu nivel.");
                return;
            }

            auto chooser = aiauto::LayoutChooserPopup::create(parsedLayouts.layouts);
            if (!chooser) {
                showMessage("AI Auto Layout", "No se pudo construir la vista previa. Tu nivel permanece intacto.");
                return;
            }
            chooser->show();
        });
    }
}

class $modify(AIAutoLayoutEditor, EditorUI) {
    struct Fields {
        CCMenuItemSpriteExtra* aiOption = nullptr;
        CCMenuItemSpriteExtra* mp3Option = nullptr;
        CCMenuItemSpriteExtra* bpmOption = nullptr;
        bool expanded = false;
    };

    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;
        if (!Mod::get()->getSettingValue<bool>("show-floating-bubble")) return true;

        auto winSize = CCDirector::sharedDirector()->getWinSize();
        auto menu = CCMenu::create();
        menu->setPosition({winSize.width - 42.f, winSize.height * 0.48f});
        menu->setID("ai-auto-layout-floating-menu");

        auto aiGlyph = CCLabelBMFont::create("AI", "bigFont.fnt");
        if (aiGlyph) aiGlyph->setScale(0.62f);
        auto bubbleSprite = CircleButtonSprite::create(
            aiGlyph, CircleBaseColor::Blue, CircleBaseSize::Small
        );
        if (!bubbleSprite) {
            bubbleSprite = CircleButtonSprite::createWithSpriteFrameName(
                "GJ_infoIcon_001.png", 0.75f, CircleBaseColor::Blue, CircleBaseSize::Small
            );
        }
        if (!bubbleSprite) return true;

        auto bubble = CCMenuItemSpriteExtra::create(
            bubbleSprite, this, menu_selector(AIAutoLayoutEditor::onToggleBubble)
        );
        bubble->setID("ai-auto-layout-bubble");
        menu->addChild(bubble);

        auto makeOption = [this, menu](char const* title, SEL_MenuHandler callback, CCPoint pos) {
            auto sprite = ButtonSprite::create(title, "bigFont.fnt", "GJ_button_04.png", 0.7f);
            auto item = CCMenuItemSpriteExtra::create(sprite, this, callback);
            item->setPosition(pos);
            item->setVisible(false);
            item->setEnabled(false);
            menu->addChild(item);
            return item;
        };

        m_fields->aiOption = makeOption(
            "Generar", menu_selector(AIAutoLayoutEditor::onOpenAIGenerator), {-92.f, 66.f}
        );
        m_fields->mp3Option = makeOption(
            "MP3", menu_selector(AIAutoLayoutEditor::onPickMP3), {-92.f, 0.f}
        );
#if defined(GEODE_IS_ANDROID)
        m_fields->bpmOption = makeOption(
            "BPM", menu_selector(AIAutoLayoutEditor::onUseLevelSong), {-92.f, -66.f}
        );
#else
        m_fields->bpmOption = makeOption(
            "Canción", menu_selector(AIAutoLayoutEditor::onUseLevelSong), {-92.f, -66.f}
        );
#endif

        auto floatMotion = CCRepeatForever::create(CCSequence::create(
            CCMoveBy::create(1.15f, {0.f, 4.f}),
            CCMoveBy::create(1.15f, {0.f, -4.f}),
            nullptr
        ));
        menu->runAction(floatMotion);
        auto pulse = CCRepeatForever::create(CCSequence::create(
            CCScaleTo::create(0.85f, 1.07f),
            CCScaleTo::create(0.85f, 1.0f),
            nullptr
        ));
        bubble->runAction(pulse);

        this->addChild(menu, 1000);
        return true;
    }

    void setBubbleExpanded(bool expanded) {
        m_fields->expanded = expanded;
        for (auto item : {m_fields->aiOption, m_fields->mp3Option, m_fields->bpmOption}) {
            if (!item) continue;
            item->setVisible(expanded);
            item->setEnabled(expanded);
        }
    }

    void onToggleBubble(CCObject*) {
        setBubbleExpanded(!m_fields->expanded);
    }

    void onOpenAIGenerator(CCObject*) {
        setBubbleExpanded(false);
        auto mod = Mod::get();
        auto prompt = mod->getSettingValue<std::string>("prompt");
        auto mode = mod->getSettingValue<std::string>("gamemode");
        auto popup = AIGeneratorPopup::create(
            prompt, mode,
            [](std::string const& description, std::string const& selectedMode) {
                startGeneration(description, selectedMode);
            }
        );
        if (popup) popup->show();
        else showMessage("AI Auto Layout", "No se pudo abrir el menú de generación.");
    }

    void onUseLevelSong(CCObject*) {
        setBubbleExpanded(false);
        Mod::get()->setSavedValue("music-file-path", std::string{});
#if defined(GEODE_IS_ANDROID)
        showMessage("AI Auto Layout", "MP3 quitado. Se usará el BPM manual configurado.");
#else
        showMessage("AI Auto Layout", "Se usará la canción configurada en el nivel actual.");
#endif
    }

    void onPickMP3(CCObject*) {
        setBubbleExpanded(false);
        utils::file::FilePickOptions options;
        options.filters = {
            utils::file::FilePickOptions::Filter{
                .description = "MP3 audio",
                .files = {"*.mp3"}
            }
        };
        async::spawn(utils::file::pick(utils::file::PickMode::OpenFile, options),
            [](utils::file::PickResult result) {
                if (!result) {
                    showMessage("AI Auto Layout", "No se pudo abrir el selector de archivos.");
                    return;
                }
                auto selected = result.unwrap();
                if (!selected) return;
                Mod::get()->setSavedValue("music-file-path", selected->string());
                showMessage("AI Auto Layout", "MP3 seleccionado. La próxima generación analizará su audio.");
            }
        );
    }
};
