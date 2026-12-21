#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/utils/web.hpp>
#include <Geode/utils/file.hpp>
#include <Geode/utils/base64.hpp>

#include "AIAutoLayout/LayoutJson.hpp"
#include "AIAutoLayout/LayoutChooserPopup.hpp"
#include "AIAutoLayout/Validation.hpp"

#include <cmath>
#include <cstdint>
#include <random>
#include <span>
#include <string>

using namespace geode::prelude;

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

    void startGeneration() {
        auto mod = Mod::get();
        auto endpoint = mod->getSettingValue<std::string>("api-endpoint", "");
        if (endpoint.empty()) endpoint = kDefaultEndpoint;
        while (!endpoint.empty() && endpoint.back() == '/') endpoint.pop_back();
        if (endpoint.rfind("https://", 0) != 0) {
            showMessage("AI Auto Layout", "La URL del servidor debe comenzar con https://. Se puede corregir en los ajustes del mod.");
            return;
        }

        auto prompt = mod->getSettingValue<std::string>("prompt");
        if (prompt.empty() || prompt.size() > 1200) {
            showMessage("AI Auto Layout", "La descripción debe tener entre 1 y 1200 caracteres.");
            return;
        }

        matjson::Value body = matjson::Value::object();
        body["client_id"] = getInstallationId();
        body["prompt"] = prompt;
        body["difficulty"] = mod->getSettingValue<std::string>("difficulty");
        body["mode"] = mod->getSettingValue<std::string>("gamemode");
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
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;

        auto makeBubble = [](char const* caption, CCObject* target, SEL_MenuHandler selector) {
            auto background = CCSprite::createWithSpriteFrameName("GJ_button_04.png");
            if (!background) background = CCSprite::createWithSpriteFrameName("GJ_button_01.png");
            if (background) background->setScale(0.58f);
            auto label = CCLabelBMFont::create(caption, "bigFont.fnt");
            label->setScale(0.43f);
            auto item = CCMenuItemSpriteExtra::create(background, target, selector);
            if (item) {
                label->setPosition({background->getContentSize().width / 2.f, background->getContentSize().height / 2.f});
                item->addChild(label, 5);
                auto floatMotion = CCRepeatForever::create(CCSequence::create(
                    CCMoveBy::create(1.15f, {0.f, 3.5f}),
                    CCMoveBy::create(1.15f, {0.f, -3.5f}),
                    nullptr
                ));
                item->runAction(floatMotion);
            }
            return item;
        };
        auto button = makeBubble("AI", this, menu_selector(AIAutoLayoutEditor::onOpenAIGenerator));

        auto menu = CCMenu::create();
        menu->addChild(button);
        button->setPosition({34.f, 255.f});

        auto musicButton = makeBubble("MP3", this, menu_selector(AIAutoLayoutEditor::onPickMP3));
        musicButton->setPosition({82.f, 255.f});
        menu->addChild(musicButton);

#if defined(GEODE_IS_ANDROID)
        auto levelSongButton = makeBubble("BPM", this, menu_selector(AIAutoLayoutEditor::onUseLevelSong));
#else
        auto levelSongButton = makeBubble("LEVEL", this, menu_selector(AIAutoLayoutEditor::onUseLevelSong));
#endif
        levelSongButton->setPosition({135.f, 255.f});
        menu->addChild(levelSongButton);

        menu->setPosition(CCPointZero);
        this->addChild(menu, 1000);
        return true;
    }

    void onOpenAIGenerator(CCObject*) {
        startGeneration();
    }

    void onUseLevelSong(CCObject*) {
        Mod::get()->setSavedValue("music-file-path", std::string{});
#if defined(GEODE_IS_ANDROID)
        showMessage("AI Auto Layout", "MP3 quitado. Se usará el BPM manual configurado.");
#else
        showMessage("AI Auto Layout", "Se usará la canción configurada en el nivel actual.");
#endif
    }

    void onPickMP3(CCObject*) {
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
