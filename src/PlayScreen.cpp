#include "PlayScreen.h"
#include "Constants.h"

PlayScreen::PlayScreen() = default;

void PlayScreen::startNewGame() {
    m_levelManager.loadLevelList("levels/levels.txt");
    m_levelManager.loadCurrentLevel();
    m_levelManager.getCurrentLevel().setScoreManager(&m_scoreManager);
    m_scoreManager.resetScore();
}

int PlayScreen::getScore() const {
    return m_scoreManager.getCurrentScore();
}

void PlayScreen::handleEvent(const sf::Event& event, sf::RenderWindow& /*window*/) {
    // Player input (movement, jump, shoot)
    m_levelManager.getCurrentLevel().handleEvent(event);

    // Escape pauses the game
    if (auto* key = event.getIf<sf::Event::KeyPressed>()) {
        if (key->code == sf::Keyboard::Key::Escape)
            requestTransition(GameState::Paused);
    }
}

void PlayScreen::update(float deltaTime) {
    m_levelManager.getCurrentLevel().update(deltaTime);
    m_levelManager.getCurrentLevel().updateCamera();

    // Player died -> game over (the final score is read by Game in changeState)
    if (!m_levelManager.getCurrentLevel().getPlayer().isAlive()) {
        requestTransition(GameState::GameOver);
        return;
    }

    // Level finished -> advance to the next one, or win if it was the last
    if (m_levelManager.getCurrentLevel().isCompleted()) {
        if (m_levelManager.hasMoreLevels()) {
            // Carry the lives meter over: the next level builds a fresh
            // Player, so hand it the life count from the level just finished.
            const int lives = m_levelManager.getCurrentLevel().getPlayer().getLives();
            m_levelManager.advanceToNextLevel();
            m_levelManager.loadCurrentLevel();
            m_levelManager.getCurrentLevel().setScoreManager(&m_scoreManager);
            m_levelManager.getCurrentLevel().getPlayer().setLives(lives);
        } else {
            requestTransition(GameState::Victory);
        }
    }
}

void PlayScreen::draw(sf::RenderWindow& window) const {
    // Background stays fixed on screen (no scrolling) — like a skybox
    window.setView(window.getDefaultView());
    m_levelManager.getCurrentLevel().drawBackground(window);

    // World drawn through the scrolling camera
    window.setView(m_levelManager.getCurrentLevel().getCamera());
    m_levelManager.getCurrentLevel().draw(window);

    // HUD drawn in fixed screen coordinates, on top of the world
    window.setView(window.getDefaultView());
    drawHUD(window);

    // Boss level: show the current objective banner at the top.
    const Level& level = m_levelManager.getCurrentLevel();
    if (level.isBossLevel()) {
        m_hud.drawObjective(window, level.isBossDefeated()
            ? "The princess is free - reach her to win!"
            : "Defeat the guardian to rescue the princess!");
    }
}

void PlayScreen::drawHUD(sf::RenderWindow& window) const {
    const Player& player = m_levelManager.getCurrentLevel().getPlayer();

    std::vector<HUD::PowerUpInfo> active;
    if (player.hasShield())
        active.push_back({"Shield", Constants::SHIELD_COLOR, player.getShieldTimeLeft()});
    if (player.hasMagnet())
        active.push_back({"Magnet", Constants::MAGNET_COLOR, player.getMagnetTimeLeft()});

    m_hud.draw(window, player.getLives(), Constants::PLAYER_INITIAL_LIVES,
               m_scoreManager.getCoins(), player.getTntCount(), active);
}
