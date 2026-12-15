#pragma once

#include "GameState.h"
#include <SFML/Graphics.hpp>

// Abstract base class for all UI screens (Menu, Help, Pause, etc.).
// Each screen handles its own events, updates, and rendering.
class Screen {
public:
    Screen();
    virtual ~Screen() = default;

    // Handle input events (pure virtual)
    virtual void handleEvent(const sf::Event& event, sf::RenderWindow& window) = 0;

    // Update screen animations/logic (pure virtual)
    virtual void update(float deltaTime) = 0;

    // Draw the screen (pure virtual)
    virtual void draw(sf::RenderWindow& window) const = 0;

    // State transition helpers
    GameState getNextState() const;
    bool wantsTransition() const;
    void resetTransition();

protected:
    // Request a transition to another game state
    void requestTransition(GameState nextState);

    GameState m_nextState = GameState::Menu;
    bool m_transition = false;
};
