#pragma once

#include "GameState.h"
#include "Screen.h"
#include "StateFactory.h"
#include <SFML/Graphics.hpp>
#include <memory>
#include <unordered_map>

class PlayScreen;

// Main game class – owns the window and screens, and orchestrates state
// transitions. Each game state (menu, play, pause, ...) is a Screen built by
// the StateFactory; the gameplay itself lives in PlayScreen.
// Runs the game loop: processEvents -> update -> render.
class Game {
public:
    Game();

    // Run the main game loop (blocks until the window is closed)
    void run();

private:
    // Game-loop phases
    void processEvents();
    void update(float deltaTime);
    void render();

    // State management
    void changeState(GameState newState);
    void initScreens();

    // Entering an end screen (GameOver/Victory): hand it the final score and
    // play its jingle (stopping the background music first). Templated on the
    // concrete screen type because setFinalScore isn't part of the base
    // Screen interface — the same code serves both end screens.
    template <typename ScreenT>
    void enterEndScreen(GameState state, const char* jingle);

    sf::RenderWindow m_window;
    sf::Clock m_clock;
    GameState m_currentState = GameState::Menu;

    // Creates the Screen object for each game state
    StateFactory m_stateFactory;

    // One screen instance per state (built by m_stateFactory)
    std::unordered_map<GameState, std::unique_ptr<Screen>> m_screens;

    // Non-owning shortcut to the Playing screen (lives in m_screens). Used to
    // start a new run and to read the final score for the end screens.
    PlayScreen* m_playScreen = nullptr;
};
