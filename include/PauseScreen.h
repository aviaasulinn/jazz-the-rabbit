#pragma once

#include "Screen.h"
#include <vector>
#include <memory>

// Pause overlay shown when the game is paused.
class PauseScreen : public Screen {
public:
    PauseScreen();

    void handleEvent(const sf::Event& event, sf::RenderWindow& window) override;
    void update(float deltaTime) override;
    void draw(sf::RenderWindow& window) const override;

private:
    std::unique_ptr<sf::Text> m_pauseTitle;
    std::vector<std::unique_ptr<sf::Text>> m_options; // Resume, Main Menu
    int m_selectedIndex = 0;
    sf::RectangleShape m_overlay; // semi-transparent dark background
};
