#include "Game.h"
#include "Constants.h"
#include "AudioManager.h"
#include "PlayScreen.h"
// Screen creation is handled by StateFactory. GameOver/Victory are still
// included directly because Game down-casts to them to push the final score.
#include "GameOverScreen.h"
#include "VictoryScreen.h"
#include <SFML/Audio/Listener.hpp>

Game::Game()
    : m_window(sf::VideoMode({static_cast<unsigned>(Constants::WINDOW_WIDTH),
                              static_cast<unsigned>(Constants::WINDOW_HEIGHT)}),
               "Jazz the Rabbit - Adventure Edition") {
    m_window.setFramerateLimit(Constants::FRAME_RATE_LIMIT);
    // Disable auto-repeat so holding a key fires KeyPressed only once.
    // Needed for accurate double-tap detection (jump key).
    m_window.setKeyRepeatEnabled(false);
    initScreens();
    // Background music starts right away, on the menu, and loops from there.
    AudioManager::instance().playMusic(Constants::SOUND_BACKGROUND, /*loop=*/true);
}

void Game::run() {
    while (m_window.isOpen()) {
        float deltaTime = m_clock.restart().asSeconds();
        // Cap deltaTime so a slow frame (e.g. first-time texture loading)
        // doesn't cause physics to tunnel through walls or enemies.
        if (deltaTime > Constants::MAX_DELTA_TIME) deltaTime = Constants::MAX_DELTA_TIME;
        processEvents();
        update(deltaTime);
        render();
    }
}

void Game::processEvents() {
    while (const auto event = m_window.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            m_window.close();
            return;
        }

        // Global mute toggle: 'M' works on every screen. Uses SFML's global
        // volume so it silences music and sound effects alike.
        if (auto* key = event->getIf<sf::Event::KeyPressed>();
            key && key->code == sf::Keyboard::Key::M) {
            bool muted = (sf::Listener::getGlobalVolume() <= 0.f);
            sf::Listener::setGlobalVolume(muted ? 100.f : 0.f);
            continue;
        }

        // Forward events to the current state's screen. Each screen (including
        // PlayScreen) handles its own input.
        auto it = m_screens.find(m_currentState);
        if (it != m_screens.end())
            it->second->handleEvent(*event, m_window);
    }
}

void Game::update(float deltaTime) {
    // Update the current state and honour any transition it requests.
    auto it = m_screens.find(m_currentState);
    if (it != m_screens.end()) {
        it->second->update(deltaTime);
        if (it->second->wantsTransition()) {
            GameState next = it->second->getNextState();
            it->second->resetTransition();
            changeState(next);
        }
    }
}

void Game::render() {
    m_window.clear(Constants::CLEAR_COLOR);

    // The current screen draws itself. PlayScreen draws the world + HUD through
    // its own views; the other screens draw in default (window) coordinates.
    m_window.setView(m_window.getDefaultView());
    auto it = m_screens.find(m_currentState);
    if (it != m_screens.end())
        it->second->draw(m_window);

    m_window.display();
}

void Game::changeState(GameState newState) {
    if (newState == GameState::Playing && m_currentState != GameState::Paused) {
        // Start a fresh run when entering Playing from Menu (not from Pause
        // resume). Reset the frame clock so the next frame's deltaTime doesn't
        // include the loading time we just spent (seconds on the first load).
        if (m_playScreen) m_playScreen->startNewGame();
        m_clock.restart();
    }

    // Hand the final score to the end screens as we enter them, and play the
    // matching jingle.
    if (newState == GameState::GameOver)
        enterEndScreen<GameOverScreen>(newState, Constants::SOUND_GAME_OVER);
    if (newState == GameState::Victory)
        enterEndScreen<VictoryScreen>(newState, Constants::SOUND_VICTORY);

    // Background music plays on every screen except the end-screen jingles.
    // Only (re)start it if it isn't already playing — so moving between
    // Menu/Play/Pause/Help never restarts the track, but returning to the menu
    // after Game Over/Victory brings it back.
    if (newState != GameState::GameOver && newState != GameState::Victory
        && !AudioManager::instance().isMusicPlaying()) {
        AudioManager::instance().playMusic(Constants::SOUND_BACKGROUND, /*loop=*/true);
    }

    m_currentState = newState;
}

void Game::initScreens() {
    // Ask the factory to build the screen for every registered state.
    m_screens = m_stateFactory.createAll();
    // Cache the Playing screen so we can drive new runs and read the score.
    m_playScreen = dynamic_cast<PlayScreen*>(m_screens[GameState::Playing].get());
}

template <typename ScreenT>
void Game::enterEndScreen(GameState state, const char* jingle) {
    if (!m_playScreen) return;
    if (auto* screen = dynamic_cast<ScreenT*>(m_screens[state].get()))
        screen->setFinalScore(m_playScreen->getScore());
    // The background music stops so the jingle doesn't clash with it.
    AudioManager::instance().stopMusic();
    AudioManager::instance().playSound(jingle);
}
