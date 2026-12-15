#include "LevelManager.h"
#include <fstream>

void LevelManager::loadLevelList(const std::string& filename) {
    m_levelFiles.clear();
    std::ifstream file(filename);
    std::string line;
    while (std::getline(file, line)) {
        // Strip trailing \r (Windows line endings)
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (!line.empty()) m_levelFiles.push_back(line);
    }
    m_currentIndex = 0;
}

void LevelManager::loadCurrentLevel() {
    m_currentLevel = std::make_unique<Level>();
    // Out-of-range index (e.g. empty level list) passes "" down, and Map falls
    // back to its tiny built-in test level instead of crashing.
    std::string file = (m_currentIndex < static_cast<int>(m_levelFiles.size()))
        ? m_levelFiles[m_currentIndex] : "";
    m_currentLevel->loadFromFile(file);
}

void LevelManager::advanceToNextLevel() { ++m_currentIndex; }
Level& LevelManager::getCurrentLevel() { return *m_currentLevel; }
const Level& LevelManager::getCurrentLevel() const { return *m_currentLevel; }
bool LevelManager::hasMoreLevels() const { return m_currentIndex + 1 < static_cast<int>(m_levelFiles.size()); }
