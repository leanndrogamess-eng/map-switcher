#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>

using namespace geode::prelude;

namespace {
    // Niveis oficiais: de Stereo Madness (1) ate Dash (22)
    constexpr int FIRST_MAIN = 1;
    constexpr int LAST_MAIN = 22;

    int wrap(int index, int size) {
        return (index % size + size) % size;
    }

    // Procura o proximo mapa (direction = 1) ou o anterior (direction = -1)
    // na mesma categoria do mapa atual: oficiais, criados por voce ou salvos.
    GJGameLevel* findLevel(GJGameLevel* current, int direction) {
        auto glm = GameLevelManager::get();

        if (current->m_levelType == GJLevelType::Main) {
            int id = current->m_levelID.value();
            if (id < FIRST_MAIN || id > LAST_MAIN) return nullptr;
            int count = LAST_MAIN - FIRST_MAIN + 1;
            int next = wrap(id - FIRST_MAIN + direction, count) + FIRST_MAIN;
            return glm->getMainLevel(next, false);
        }

        bool isEditor = current->m_levelType == GJLevelType::Editor;
        CCArray* levels = isEditor
            ? LocalLevelManager::get()->m_localLevels
            : glm->getSavedLevels(false, 0);
        if (!levels || levels->count() == 0) return nullptr;

        int size = static_cast<int>(levels->count());
        int index = -1;
        for (int i = 0; i < size; i++) {
            auto level = static_cast<GJGameLevel*>(levels->objectAtIndex(i));
            bool same = level == current || (!isEditor &&
                level->m_levelID.value() == current->m_levelID.value());
            if (same) {
                index = i;
                break;
            }
        }
        if (index == -1) index = direction > 0 ? -1 : 0;

        // Pula mapas vazios ou que ainda nao foram baixados
        for (int step = 1; step <= size; step++) {
            int i = wrap(index + direction * step, size);
            auto level = static_cast<GJGameLevel*>(levels->objectAtIndex(i));
            if (level != current && !level->m_levelString.empty()) {
                return level;
            }
        }
        return nullptr;
    }
}

// Tela preta intermediaria: deixa o mapa antigo ser destruido
// antes de o novo ser criado.
class SwitchLayer : public CCLayer {
protected:
    Ref<GJGameLevel> m_level;

    bool init(GJGameLevel* level) {
        if (!CCLayer::init()) return false;
        m_level = level;
        this->scheduleOnce(schedule_selector(SwitchLayer::startLevel), 0.2f);
        return true;
    }

    void startLevel(float) {
        auto scene = PlayLayer::scene(m_level, false);
        CCDirector::get()->replaceScene(CCTransitionFade::create(0.5f, scene));
    }

public:
    static CCScene* scene(GJGameLevel* level) {
        auto layer = new SwitchLayer();
        if (layer->init(level)) {
            layer->autorelease();
            auto scene = CCScene::create();
            scene->addChild(layer);
            return scene;
        }
        delete layer;
        return nullptr;
    }
};

class $modify(MapSwitcherPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto playLayer = PlayLayer::get();
        if (!playLayer) return;

        auto size = CCDirector::get()->getWinSize();
        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        menu->setID("switch-menu"_spr);

        auto prevSprite = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        prevSprite->setScale(0.7f);
        auto prev = CCMenuItemSpriteExtra::create(
            prevSprite, this, menu_selector(MapSwitcherPauseLayer::onPrevMap));
        prev->setPosition({25.f, size.height / 2});
        prev->setID("previous-map-button"_spr);
        menu->addChild(prev);

        auto nextSprite = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        nextSprite->setScale(0.7f);
        nextSprite->setFlipX(true);
        auto next = CCMenuItemSpriteExtra::create(
            nextSprite, this, menu_selector(MapSwitcherPauseLayer::onNextMap));
        next->setPosition({size.width - 25.f, size.height / 2});
        next->setID("next-map-button"_spr);
        menu->addChild(next);

        this->addChild(menu, 10);
    }

    void onPrevMap(CCObject*) {
        this->switchMap(-1);
    }

    void onNextMap(CCObject*) {
        this->switchMap(1);
    }

    void switchMap(int direction) {
        auto playLayer = PlayLayer::get();
        if (!playLayer || !playLayer->m_level) return;

        Ref<GJGameLevel> target = findLevel(playLayer->m_level, direction);
        if (!target) {
            Notification::create("Nenhum outro mapa disponivel", NotificationIcon::Warning)->show();
            return;
        }

        // Sai do mapa atual do jeito normal (salva o progresso)
        playLayer->onQuit();
        // Substitui a transicao de saida pela troca de mapa
        CCDirector::get()->replaceScene(SwitchLayer::scene(target));
    }
};
#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/ui/ScrollLayer.hpp>

using namespace geode::prelude;

namespace {
    constexpr int FIRST_MAIN = 1;
    constexpr int LAST_MAIN = 22;

    int wrap(int index, int size) {
        return (index % size + size) % size;
    }

    GJGameLevel* findLevel(GJGameLevel* current, int direction) {
        auto glm = GameLevelManager::get();

        if (current->m_levelType == GJLevelType::Main) {
            int id = current->m_levelID.value();
            if (id < FIRST_MAIN || id > LAST_MAIN) return nullptr;
            int count = LAST_MAIN - FIRST_MAIN + 1;
            int next = wrap(id - FIRST_MAIN + direction, count) + FIRST_MAIN;
            return glm->getMainLevel(next, false);
        }

        bool isEditor = current->m_levelType == GJLevelType::Editor;
        CCArray* levels = isEditor
            ? LocalLevelManager::get()->m_localLevels
            : glm->getSavedLevels(false, 0);
        if (!levels || levels->count() == 0) return nullptr;

        int size = static_cast<int>(levels->count());
        int index = -1;
        for (int i = 0; i < size; i++) {
            auto level = static_cast<GJGameLevel*>(levels->objectAtIndex(i));
            bool same = level == current || (!isEditor &&
                level->m_levelID.value() == current->m_levelID.value());
            if (same) {
                index = i;
                break;
            }
        }
        if (index == -1) index = direction > 0 ? -1 : 0;

        for (int step = 1; step <= size; step++) {
            int i = wrap(index + direction * step, size);
            auto level = static_cast<GJGameLevel*>(levels->objectAtIndex(i));
            if (level != current && !level->m_levelString.empty()) {
                return level;
            }
        }
        return nullptr;
    }
}

class SwitchLayer : public CCLayer {
protected:
    Ref<GJGameLevel> m_level;

    bool init(GJGameLevel* level) {
        if (!CCLayer::init()) return false;
        m_level = level;
        this->scheduleOnce(schedule_selector(SwitchLayer::startLevel), 0.2f);
        return true;
    }

    void startLevel(float) {
        auto scene = PlayLayer::scene(m_level, false, false);
        CCDirector::get()->replaceScene(CCTransitionFade::create(0.5f, scene));
    }

public:
    static CCScene* scene(GJGameLevel* level) {
        auto layer = new SwitchLayer();
        if (layer->init(level)) {
            layer->autorelease();
            auto scene = CCScene::create();
            scene->addChild(layer);
            return scene;
        }
        delete layer;
        return nullptr;
    }
};

static void switchToLevel(GJGameLevel* level) {
    auto playLayer = PlayLayer::get();
    if (!playLayer || !level) return;

    Ref<GJGameLevel> target = level;
    playLayer->onQuit();
    if (auto scene = SwitchLayer::scene(target)) {
        CCDirector::get()->replaceScene(scene);
    }
}

class LevelListPopup : public geode::Popup {
protected:
    bool initList() {
        if (!Popup::init(360.f, 260.f)) return false;
        this->setTitle("Mapas salvos");

        auto scroll = ScrollLayer::create({320.f, 190.f});
        scroll->m_contentLayer->setLayout(ScrollLayer::createDefaultListLayout());

        int added = 0;
        auto levels = GameLevelManager::get()->getSavedLevels(false, 0);
        int count = levels ? static_cast<int>(levels->count()) : 0;

        for (int i = 0; i < count; i++) {
            auto level = static_cast<GJGameLevel*>(levels->objectAtIndex(i));
            if (level->m_levelString.empty()) continue;

            auto row = CCNode::create();
            row->setContentSize({320.f, 32.f});

            auto name = CCLabelBMFont::create(level->m_levelName.c_str(), "bigFont.fnt");
            name->setAnchorPoint({0.f, 0.5f});
            name->setPosition({10.f, 16.f});
            name->limitLabelWidth(220.f, 0.5f, 0.1f);
            row->addChild(name);

            auto menu = CCMenu::create();
            menu->setPosition({0.f, 0.f});

            auto sprite = ButtonSprite::create("Jogar");
            sprite->setScale(0.6f);
            auto button = CCMenuItemSpriteExtra::create(
                sprite, this, menu_selector(LevelListPopup::onPick));
            button->setPosition({280.f, 16.f});
            button->setUserObject(level);
            menu->addChild(button);
            row->addChild(menu);

            scroll->m_contentLayer->addChild(row);
            added++;
        }

        scroll->m_contentLayer->updateLayout();
        scroll->scrollToTop();
        scroll->ignoreAnchorPointForPosition(false);
        scroll->setAnchorPoint({0.5f, 0.5f});
        scroll->setPosition({m_size.width / 2, m_size.height / 2 - 12.f});
        m_mainLayer->addChild(scroll);

        if (added == 0) {
            auto empty = CCLabelBMFont::create("Nenhum mapa salvo", "bigFont.fnt");
            empty->setScale(0.5f);
            empty->setPosition({m_size.width / 2, m_size.height / 2});
            m_mainLayer->addChild(empty);
        }
        return true;
    }

    void onPick(CCObject* sender) {
        auto object = static_cast<CCNode*>(sender)->getUserObject();
        Ref<GJGameLevel> level = static_cast<GJGameLevel*>(object);
        this->onClose(nullptr);
        switchToLevel(level);
    }

public:
    static LevelListPopup* create() {
        auto popup = new LevelListPopup();
        if (popup->initList()) {
            popup->autorelease();
            return popup;
        }
        delete popup;
        return nullptr;
    }
};

class $modify(MapSwitcherPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        if (!PlayLayer::get()) return;

        auto size = CCDirector::get()->getWinSize();
        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        menu->setID("switch-menu"_spr);

        auto prevSprite = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        prevSprite->setScale(0.7f);
        auto prev = CCMenuItemSpriteExtra::create(
            prevSprite, this, menu_selector(MapSwitcherPauseLayer::onPrevMap));
        prev->setPosition({25.f, size.height / 2});
        prev->setID("previous-map-button"_spr);
        menu->addChild(prev);

        auto nextSprite = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        nextSprite->setScale(0.7f);
        nextSprite->setFlipX(true);
        auto next = CCMenuItemSpriteExtra::create(
            nextSprite, this, menu_selector(MapSwitcherPauseLayer::onNextMap));
        next->setPosition({size.width - 25.f, size.height / 2});
        next->setID("next-map-button"_spr);
        menu->addChild(next);

        auto listSprite = ButtonSprite::create("Mapas");
        listSprite->setScale(0.5f);
        auto list = CCMenuItemSpriteExtra::create(
            listSprite, this, menu_selector(MapSwitcherPauseLayer::onMapList));
        list->setPosition({32.f, size.height / 2 - 40.f});
        list->setID("map-list-button"_spr);
        menu->addChild(list);

        this->addChild(menu, 10);
    }

    void onPrevMap(CCObject*) {
        this->changeMap(-1);
    }

    void onNextMap(CCObject*) {
        this->changeMap(1);
    }

    void onMapList(CCObject*) {
        if (auto popup = LevelListPopup::create()) {
            popup->show();
        }
    }

    void changeMap(int direction) {
        auto playLayer = PlayLayer::get();
        if (!playLayer || !playLayer->m_level) return;

        auto target = findLevel(playLayer->m_level, direction);
        if (!target) {
            Notification::create("Nenhum outro mapa disponivel", NotificationIcon::Warning)->show();
            return;
        }
        switchToLevel(target);
    }
};
