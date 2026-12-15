#pragma once

#include "Screen.h"
#include <memory>

// Displayed when the player completes all levels.
class VictoryScreen : public Screen {
public:
    VictoryScreen();

    void handleEvent(const sf::Event& event, sf::RenderWindow& window) override;
    void update(float deltaTime) override;
    void draw(sf::RenderWindow& window) const override;

    // Set the final score to display
    void setFinalScore(int score);

private:
    std::unique_ptr<sf::Sprite> m_background; // full-screen backdrop
    std::unique_ptr<sf::Text> m_victoryText;
    std::unique_ptr<sf::Text> m_scoreText;
    std::unique_ptr<sf::Text> m_continuePrompt;
    int m_finalScore = 0;
};
