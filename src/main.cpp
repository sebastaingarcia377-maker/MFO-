#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/utils/async.hpp>
#include <Geode/utils/file.hpp>

using namespace geode::prelude;

namespace mgo {
    std::string selected() {
        return Mod::get()->getSavedValue<std::string>("cancion");
    }

    // Reproduce la cancion elegida en bucle en el canal de musica
    void play(std::string const& path) {
        Mod::get()->setSavedValue<std::string>("cancion", path);
        auto engine = FMODAudioEngine::sharedEngine();
        engine->stopAllMusic(true);
        engine->playMusic(path, true, 0.f, 0);
    }

    void stop() {
        Mod::get()->setSavedValue<std::string>("cancion", "");
        FMODAudioEngine::sharedEngine()->stopAllMusic(true);
    }
}

class MGOPopup : public Popup {
protected:
    bool init() {
        if (!Popup::init(360.f, 270.f)) return false;
        this->setTitle("MGO - Musica (beta)");

        auto scroll = ScrollLayer::create(CCSize{ 320.f, 170.f });
        scroll->setPosition({ 20.f, 55.f });
        m_mainLayer->addChild(scroll);

        std::vector<std::pair<std::string, std::string>> songs;

        // Canciones descargadas (Newgrounds / biblioteca de musica)
        auto manager = MusicDownloadManager::sharedState();
        if (auto downloaded = manager->getDownloadedSongs()) {
            for (auto song : CCArrayExt<SongInfoObject*>(downloaded)) {
                std::string path = manager->pathForSong(song->m_songID);
                std::string name = std::string(song->m_songName) + " - " + std::string(song->m_artistName);
                songs.emplace_back(name, path);
            }
        }

        // Canciones oficiales del juego
        for (int i = 0; i < 22; ++i) {
            songs.emplace_back(
                std::string(LevelTools::getAudioTitle(i)),
                std::string(LevelTools::getAudioFileName(i))
            );
        }

        constexpr float rowHeight = 30.f;
        float height = std::max(170.f, rowHeight * songs.size());
        scroll->m_contentLayer->setContentSize({ 320.f, height });

        auto menu = CCMenu::create();
        menu->setPosition({ 0.f, 0.f });
        menu->setContentSize({ 320.f, height });
        scroll->m_contentLayer->addChild(menu);

        float y = height - rowHeight / 2.f;
        for (auto const& [name, path] : songs) {
            auto label = CCLabelBMFont::create(name.c_str(), "bigFont.fnt");
            label->limitLabelWidth(300.f, .45f, .1f);
            auto item = CCMenuItemExt::createSpriteExtra(label, [this, path](CCMenuItemSpriteExtra*) {
                mgo::play(path);
                this->onClose(nullptr);
            });
            item->setPosition({ 160.f, y });
            menu->addChild(item);
            y -= rowHeight;
        }
        scroll->scrollToTop();

        auto fileButton = CCMenuItemExt::createSpriteExtra(
            ButtonSprite::create("Mi archivo"),
            [this](CCMenuItemSpriteExtra*) { this->pickFile(); }
        );
        fileButton->setScale(.7f);
        fileButton->m_baseScale = .7f;
        fileButton->setPosition({ 110.f, 28.f });
        m_buttonMenu->addChild(fileButton);

        auto stopButton = CCMenuItemExt::createSpriteExtra(
            ButtonSprite::create("Parar"),
            [this](CCMenuItemSpriteExtra*) {
                mgo::stop();
                this->onClose(nullptr);
            }
        );
        stopButton->setScale(.7f);
        stopButton->m_baseScale = .7f;
        stopButton->setPosition({ 260.f, 28.f });
        m_buttonMenu->addChild(stopButton);

        return true;
    }

    // Elegir un archivo de audio del dispositivo
    void pickFile() {
        auto options = file::FilePickOptions {
            .filters = { file::FilePickOptions::Filter {
                .description = "Audio",
                .files = { "*.mp3", "*.ogg", "*.wav" },
            }}
        };
        async::spawn(
            file::pick(file::PickMode::OpenFile, std::move(options)),
            [self = Ref<MGOPopup>(this)](file::PickResult result) {
                if (result.isErr()) {
                    FLAlertLayer::create("MGO", "No se pudo abrir el selector de archivos.", "OK")->show();
                    return;
                }
                auto picked = std::move(result).unwrap();
                if (!picked) return;

                mgo::play(picked->string());
                if (self->getParent()) self->onClose(nullptr);
            }
        );
    }

public:
    static MGOPopup* create() {
        auto ret = new MGOPopup();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class $modify(MGOEditorUI, EditorUI) {
    struct Fields {
        CCMenu* menu = nullptr;
    };

    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        auto menu = CCMenu::create();
        menu->setPosition({ 0.f, 0.f });
        menu->setID("mgo-menu"_spr);
        menu->setVisible(false);

        auto button = CCMenuItemExt::createSpriteExtra(
            ButtonSprite::create("MGO"),
            [](CCMenuItemSpriteExtra*) {
                if (auto popup = MGOPopup::create()) popup->show();
            }
        );
        button->setScale(.6f);
        button->m_baseScale = .6f;
        button->setPosition({ winSize.width / 2.f, winSize.height - 50.f });
        menu->addChild(button);

        this->addChild(menu, 100);
        m_fields->menu = menu;

        this->schedule(schedule_selector(MGOEditorUI::mgoTick), .25f);
        return true;
    }

    void mgoTick(float) {
        auto menu = m_fields->menu;
        if (!menu || !m_editorLayer) return;

        // No hacer nada mientras se entra o se sale del editor
        auto scene = CCDirector::sharedDirector()->getRunningScene();
        if (typeinfo_cast<CCTransitionScene*>(scene)) return;

        auto mode = m_editorLayer->m_playbackMode;
        auto engine = FMODAudioEngine::sharedEngine();
        auto path = mgo::selected();

        bool silent = !engine->isMusicPlaying(0);

        // Si hay silencio y ya elegiste cancion, vuelve a sonar.
        // En una prueba en pausa no se toca, para no pisar la musica del nivel.
        if (silent && !path.empty() && mode != PlaybackMode::Paused) {
            engine->playMusic(path, true, 0.f, 0);
        }

        bool ours = !path.empty() && engine->isMusicPlaying(path, 0);

        // El boton se ve en silencio o cuando suena tu cancion (para cambiarla o pararla)
        menu->setVisible(mode == PlaybackMode::Not && (silent || ours));
    }
};
