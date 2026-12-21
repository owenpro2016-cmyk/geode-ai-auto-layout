#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/utils/web.hpp>

#include "AIAutoLayout/LayoutJson.hpp"
#include "AIAutoLayout/LayoutChooserPopup.hpp"
#include "AIAutoLayout/Validation.hpp"

#include <cmath>
#include <cstdint>
#include <random>
#include <string>

using namespace geode::prelude;

namespace {
    constexpr char kDailyLimitMessage[] =
        "Tu límite diario de layouts se ha acabado. Espera al día siguiente.";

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
        auto endpoint = mod->getSettingValue<std::string>("api-endpoint");
        if (endpoint.empty() || endpoint.rfind("https://", 0) != 0) {
            showMessage("AI Auto Layout", "Configura primero la URL HTTPS del servidor de generación en los ajustes del mod.");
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
        startGeneration();
    }
};
