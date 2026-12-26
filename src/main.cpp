#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/ui/ScrollLayer.hpp>

using namespace geode::prelude;

namespace {
    constexpr int FIRST_MAIN = 1;
    constexpr int LAST_MAIN = 22;
    char const* const BUTTON_KEYS[] = {"prev", "next", "map", "edit", "move"};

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
        return {32.f, size.height / 2 - 75.f};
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
