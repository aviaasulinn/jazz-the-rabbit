#pragma once

#include "Level.h"
#include <memory>
#include <string>
#include <vector>

// Manages level progression – loading, advancing, and tracking the current level.
class LevelManager {
public:
    // Load the list of level file paths from a config file
    void loadLevelList(const std::string& filename);

    // Load (or reload) the current level from disk
    void loadCurrentLevel();

    // Advance to the next level
    void advanceToNextLevel();

    // Access the currently loaded level
    Level& getCurrentLevel();
    const Level& getCurrentLevel() const;

    bool hasMoreLevels() const;

private:
    std::vector<std::string> m_levelFiles; // paths to level text files
    std::unique_ptr<Level> m_currentLevel;
    int m_currentIndex = 0;
};
