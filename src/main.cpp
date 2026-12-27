#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/ui/ScrollLayer.hpp>

using namespace geode::prelude;

namespace {
    constexpr int FIRST_MAIN = 1;
    constexpr int LAST_MAIN = 22;
    char const* const BUTTON_KEYS[] = {"prev", "next", "map", "edit", "move", "lang"};

    // 0 = portugues, 1 = ingles, 2 = espanhol
    int language() {
        int value = Mod::get()->getSavedValue<int>("language", 0);
        return value >= 0 && value <= 2 ? value : 0;
    }

    char const* tr(char const* pt, char const* en, char const* es) {
        int value = language();
        return value == 1 ? en : value == 2 ? es : pt;
    }

    char const* languageName() {
        return tr("PT", "EN", "ES");
    }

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

    GJGameLevel* findFavorite() {
        int id = Mod::get()->getSavedValue<int>("favorite-level", 0);
        auto levels = GameLevelManager::get()->getSavedLevels(false, 0);
        if (id <= 0 || !levels) return nullptr;

        for (int i = 0; i < static_cast<int>(levels->count()); i++) {
            auto level = static_cast<GJGameLevel*>(levels->objectAtIndex(i));
            if (level->m_levelID.value() == id && !level->m_levelString.empty()) {
                return level;
            }
        }
        return nullptr;
    }

    CCPoint defaultPosition(std::string const& key) {
        auto size = CCDirector::get()->getWinSize();
        if (key == "prev") return {25.f, size.height / 2};
        if (key == "next") return {size.width - 25.f, size.height / 2};
        if (key == "map") return {32.f, size.height / 2 - 40.f};
        if (key == "edit") return {75.f, size.height / 2 - 40.f};
        if (key == "move") return {32.f, size.height / 2 - 75.f};
        return {75.f, size.height / 2 - 75.f};
    }

    CCPoint savedPosition(std::string const& key) {
        auto size = CCDirector::get()->getWinSize();
        auto def = defaultPosition(key);
        double x = Mod::get()->getSavedValue<double>(key + "-x", def.x / size.width);
        double y = Mod::get()->getSavedValue<double>(key + "-y", def.y / size.height);
        return {static_cast<float>(x * size.width), static_cast<float>(y * size.height)};
    }

    void savePosition(std::string const& key, CCPoint position) {
        auto size = CCDirector::get()->getWinSize();
        Mod::get()->setSavedValue<double>(key + "-x", position.x / size.width);
        Mod::get()->setSavedValue<double>(key + "-y", position.y / size.height);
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

static GJGameLevel* s_previous = nullptr;

static bool isFavorite(GJGameLevel* level) {
    return level->m_levelID.value() == Mod::get()->getSavedValue<int>("favorite-level", 0);
}

static void switchToLevel(GJGameLevel* level) {
    auto playLayer = PlayLayer::get();
    if (!playLayer || !level) return;

    Ref<GJGameLevel> target = level;

    auto current = playLayer->m_level;
    if (current && !isFavorite(current)) {
        current->retain();
        if (s_previous) s_previous->release();
        s_previous = current;
    }

    playLayer->onQuit();
    if (auto scene = SwitchLayer::scene(target)) {
        CCDirector::get()->replaceScene(scene);
    }
}

class LevelListPopup : public geode::Popup {
protected:
    bool m_playAfter = false;

    bool initList(bool playAfter) {
        if (!Popup::init(360.f, 260.f)) return false;
        m_playAfter = playAfter;
        this->setTitle(tr("Escolha seu mapa", "Choose your map", "Elige tu mapa"));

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
            name->limitLabelWidth(210.f, 0.5f, 0.1f);
            row->addChild(name);

            auto menu = CCMenu::create();
            menu->setPosition({0.f, 0.f});

            auto sprite = ButtonSprite::create(tr("Escolher", "Choose", "Elegir"));
            sprite->setScale(0.5f);
            auto button = CCMenuItemSpriteExtra::create(
                sprite, this, menu_selector(LevelListPopup::onPick));
            button->setPosition({275.f, 16.f});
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
            auto empty = CCLabelBMFont::create(
                tr("Nenhum mapa salvo", "No saved maps", "No hay mapas guardados"), "bigFont.fnt");
            empty->setScale(0.5f);
            empty->setPosition({m_size.width / 2, m_size.height / 2});
            m_mainLayer->addChild(empty);
        }
        return true;
    }

    void onPick(CCObject* sender) {
        auto object = static_cast<CCNode*>(sender)->getUserObject();
        Ref<GJGameLevel> level = static_cast<GJGameLevel*>(object);
        bool playAfter = m_playAfter;

        Mod::get()->setSavedValue<int>("favorite-level", level->m_levelID.value());
        this->onClose(nullptr);

        if (playAfter) {
            switchToLevel(level);
        } else {
            Notification::create(tr("Mapa escolhido", "Map chosen", "Mapa elegido"),
                NotificationIcon::Success)->show();
        }
    }

public:
    static LevelListPopup* create(bool playAfter) {
        auto popup = new LevelListPopup();
        if (popup->initList(playAfter)) {
            popup->autorelease();
            return popup;
        }
        delete popup;
        return nullptr;
    }
};

class MoveLayer : public CCLayer {
protected:
    Ref<CCNode> m_buttons;
    CCNode* m_dragged = nullptr;
    CCNode* m_done = nullptr;
    CCNode* m_reset = nullptr;
    CCPoint m_offset;

    bool init(CCNode* buttons) {
        if (!CCLayer::init()) return false;
        m_buttons = buttons;
        auto size = CCDirector::get()->getWinSize();

        this->addChild(CCLayerColor::create({0, 0, 0, 90}));

        auto label = CCLabelBMFont::create(
            tr("Arraste os botoes", "Drag the buttons", "Arrastra los botones"), "bigFont.fnt");
        label->setScale(0.6f);
        label->setPosition({size.width / 2, size.height / 2 + 40.f});
        this->addChild(label);

        m_done = ButtonSprite::create(tr("Pronto", "Done", "Listo"));
        m_done->setPosition({size.width / 2 - 60.f, size.height / 2});
        this->addChild(m_done);

        m_reset = ButtonSprite::create(tr("Padrao", "Reset", "Restablecer"));
        m_reset->setPosition({size.width / 2 + 60.f, size.height / 2});
        this->addChild(m_reset);

        this->setTouchEnabled(true);
        return true;
    }

    void registerWithTouchDispatcher() override {
        CCDirector::get()->getTouchDispatcher()->addTargetedDelegate(this, -1000, true);
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent*) override {
        m_dragged = nullptr;
        auto point = m_buttons->convertTouchToNodeSpace(touch);
        for (auto key : BUTTON_KEYS) {
            auto node = m_buttons->getChildByID(key);
            if (node && node->boundingBox().containsPoint(point)) {
                m_dragged = node;
                m_offset = node->getPosition() - point;
                break;
            }
        }
        return true;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent*) override {
        if (!m_dragged) return;
        auto size = CCDirector::get()->getWinSize();
        auto position = m_buttons->convertTouchToNodeSpace(touch) + m_offset;
        position.x = std::clamp(position.x, 15.f, size.width - 15.f);
        position.y = std::clamp(position.y, 15.f, size.height - 15.f);
        m_dragged->setPosition(position);
    }

    void ccTouchEnded(CCTouch* touch, CCEvent*) override {
        if (m_dragged) {
            savePosition(m_dragged->getID(), m_dragged->getPosition());
            m_dragged = nullptr;
            return;
        }

        auto point = this->convertTouchToNodeSpace(touch);
        if (m_reset->boundingBox().containsPoint(point)) {
            for (auto key : BUTTON_KEYS) {
                if (auto node = m_buttons->getChildByID(key)) {
                    node->setPosition(defaultPosition(key));
                    savePosition(key, defaultPosition(key));
                }
            }
        } else if (m_done->boundingBox().containsPoint(point)) {
            this->removeFromParentAndCleanup(true);
        }
    }

    void ccTouchCancelled(CCTouch*, CCEvent*) override {
        m_dragged = nullptr;
    }

public:
    static MoveLayer* create(CCNode* buttons) {
        auto layer = new MoveLayer();
        if (layer->init(buttons)) {
            layer->autorelease();
            return layer;
        }
        delete layer;
        return nullptr;
    }
};

class $modify(MapSwitcherPauseLayer, PauseLayer) {
    void addButton(CCMenu* menu, CCSprite* sprite, char const* key, SEL_MenuHandler handler) {
        auto button = CCMenuItemSpriteExtra::create(sprite, this, handler);
        button->setID(key);
        button->setPosition(savedPosition(key));
        menu->addChild(button);
    }

    void customSetup() {
        PauseLayer::customSetup();

        if (!PlayLayer::get()) return;

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        menu->setID("switch-menu"_spr);

        auto prev = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        prev->setScale(0.7f);
        this->addButton(menu, prev, "prev", menu_selector(MapSwitcherPauseLayer::onPrevMap));

        auto next = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        next->setScale(0.7f);
        next->setFlipX(true);
        this->addButton(menu, next, "next", menu_selector(MapSwitcherPauseLayer::onNextMap));

        auto map = ButtonSprite::create(tr("Mapas", "Maps", "Mapas"));
        map->setScale(0.5f);
        this->addButton(menu, map, "map", menu_selector(MapSwitcherPauseLayer::onMap));

        auto edit = CCSprite::createWithSpriteFrameName("GJ_editBtn_001.png");
        edit->setScale(28.f / edit->getContentSize().width);
        this->addButton(menu, edit, "edit", menu_selector(MapSwitcherPauseLayer::onEditMap));

        auto move = ButtonSprite::create(tr("Mover", "Move", "Mover"));
        move->setScale(0.5f);
        this->addButton(menu, move, "move", menu_selector(MapSwitcherPauseLayer::onMove));

        auto lang = ButtonSprite::create(languageName());
        lang->setScale(0.5f);
        this->addButton(menu, lang, "lang", menu_selector(MapSwitcherPauseLayer::onLanguage));

        this->addChild(menu, 10);
    }

    void setButtonText(CCNode* menu, char const* key, char const* text) {
        if (auto button = static_cast<CCMenuItemSpriteExtra*>(menu->getChildByID(key))) {
            static_cast<ButtonSprite*>(button->getNormalImage())->setString(text);
        }
    }

    void onLanguage(CCObject*) {
        Mod::get()->setSavedValue<int>("language", (language() + 1) % 3);
        if (auto menu = this->getChildByID("switch-menu"_spr)) {
            this->setButtonText(menu, "map", tr("Mapas", "Maps", "Mapas"));
            this->setButtonText(menu, "move", tr("Mover", "Move", "Mover"));
            this->setButtonText(menu, "lang", languageName());
        }
    }

    void onPrevMap(CCObject*) {
        this->changeMap(-1);
    }

    void onNextMap(CCObject*) {
        this->changeMap(1);
    }

    void onMap(CCObject*) {
        auto playLayer = PlayLayer::get();
        if (!playLayer || !playLayer->m_level) return;

        auto favorite = findFavorite();
        if (!favorite) {
            if (auto popup = LevelListPopup::create(true)) popup->show();
        } else if (!isFavorite(playLayer->m_level)) {
            switchToLevel(favorite);
        } else if (s_previous) {
            switchToLevel(s_previous);
        } else {
            Notification::create(tr("Nenhum mapa anterior", "No previous map", "No hay mapa anterior"),
                NotificationIcon::Info)->show();
        }
    }

    void onEditMap(CCObject*) {
        if (auto popup = LevelListPopup::create(false)) popup->show();
    }

    void onMove(CCObject*) {
        if (auto menu = this->getChildByID("switch-menu"_spr)) {
            if (auto layer = MoveLayer::create(menu)) this->addChild(layer, 100);
        }
    }

    void changeMap(int direction) {
        auto playLayer = PlayLayer::get();
        if (!playLayer || !playLayer->m_level) return;

        auto target = findLevel(playLayer->m_level, direction);
        if (!target) {
            Notification::create(tr("Nenhum outro mapa", "No other map", "No hay otro mapa"),
                NotificationIcon::Warning)->show();
            return;
        }
        switchToLevel(target);
    }
};
