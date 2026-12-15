#pragma once

#include "Screen.h"
#include <memory>

// Displays game instructions and controls.
class HelpScreen : public Screen {
public:
    HelpScreen();

    void handleEvent(const sf::Event& event, sf::RenderWindow& window) override;
    void update(float deltaTime) override;
    void draw(sf::RenderWindow& window) const override;

private:
    std::unique_ptr<sf::Text> m_title;
    std::unique_ptr<sf::Text> m_instructions;
    std::unique_ptr<sf::Text> m_backPrompt;
};
