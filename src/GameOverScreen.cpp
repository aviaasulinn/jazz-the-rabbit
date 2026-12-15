#include "GameOverScreen.h"
#include "ResourceManager.h"
#include "Constants.h"
#include <string>

namespace {
// Horizontally center a text on the window, placing its vertical center at y.
void centerHoriz(sf::Text& t, float y) {
    sf::FloatRect b = t.getLocalBounds();
    t.setOrigin({b.position.x + b.size.x / 2.f, b.position.y + b.size.y / 2.f});
    t.setPosition({Constants::WINDOW_WIDTH / 2.f, y});
}
} // namespace

GameOverScreen::GameOverScreen() {
    try {
        // Full-screen background, scaled to fill the window.
        auto& bg = ResourceManager::instance()
            .getTexture("resources/textures/background/game over.png");
        m_background = std::make_unique<sf::Sprite>(bg);
        sf::Vector2u ts = bg.getSize();
        m_background->setScale(
            {Constants::WINDOW_WIDTH / static_cast<float>(ts.x),
             Constants::WINDOW_HEIGHT / static_cast<float>(ts.y)});
    } catch (...) {
        // Background missing - the screen just draws on the cleared color.
    }

    try {
        auto& font = ResourceManager::instance().getFont(Constants::FONT_PATH);

        m_scoreText = std::make_unique<sf::Text>(font, "Score: 0", 48);
        m_scoreText->setFillColor(sf::Color::White);
        centerHoriz(*m_scoreText, 470.f);

        m_restartPrompt = std::make_unique<sf::Text>(font,
            "Press Enter to return to Menu", 36);
        m_restartPrompt->setFillColor(sf::Color(200, 200, 200));
        centerHoriz(*m_restartPrompt, 650.f);
    } catch (...) {}
}

void GameOverScreen::handleEvent(const sf::Event& event, sf::RenderWindow& window) {
    (void)window;
    if (auto* key = event.getIf<sf::Event::KeyPressed>()) {
        if (key->code == sf::Keyboard::Key::Enter) {
            requestTransition(GameState::Menu);
        }
    }
}

void GameOverScreen::update(float deltaTime) { (void)deltaTime; }

void GameOverScreen::draw(sf::RenderWindow& window) const {
    if (m_background) window.draw(*m_background);
    if (m_scoreText) window.draw(*m_scoreText);
    if (m_restartPrompt) window.draw(*m_restartPrompt);
}

void GameOverScreen::setFinalScore(int score) {
    m_finalScore = score;
    if (m_scoreText) {
        m_scoreText->setString("Score: " + std::to_string(score));
        centerHoriz(*m_scoreText, 470.f); // re-center: the number changed its width
    }
}
