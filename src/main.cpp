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
