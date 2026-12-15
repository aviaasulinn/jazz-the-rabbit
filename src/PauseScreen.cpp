#include "PauseScreen.h"
#include "ResourceManager.h"
#include "Constants.h"

PauseScreen::PauseScreen() {
    m_overlay.setSize({1200.f, 900.f});
    m_overlay.setFillColor(sf::Color(0, 0, 0, 128));

    try {
        auto& font = ResourceManager::instance().getFont(Constants::FONT_PATH);
        m_pauseTitle = std::make_unique<sf::Text>(font, "PAUSED", 72);
        m_pauseTitle->setFillColor(sf::Color::White);
        m_pauseTitle->setPosition({450.f, 300.f});

        auto resume = std::make_unique<sf::Text>(font, "Resume", 48);
        resume->setFillColor(sf::Color::Yellow);
        resume->setPosition({495.f, 480.f});
        m_options.push_back(std::move(resume));

        auto menu = std::make_unique<sf::Text>(font, "Main Menu", 48);
        menu->setFillColor(sf::Color::White);
        menu->setPosition({465.f, 570.f});
        m_options.push_back(std::move(menu));
    } catch (...) {}
}

void PauseScreen::handleEvent(const sf::Event& event, sf::RenderWindow& window) {
    (void)window;
    if (auto* key = event.getIf<sf::Event::KeyPressed>()) {
        if (key->code == sf::Keyboard::Key::Up) {
            if (m_selectedIndex > 0) --m_selectedIndex;
        } else if (key->code == sf::Keyboard::Key::Down) {
            if (m_selectedIndex < static_cast<int>(m_options.size()) - 1)
                ++m_selectedIndex;
        } else if (key->code == sf::Keyboard::Key::Enter) {
            switch (m_selectedIndex) {
                case 0: requestTransition(GameState::Playing); break;
                case 1: requestTransition(GameState::Menu); break;
            }
        } else if (key->code == sf::Keyboard::Key::Escape) {
            requestTransition(GameState::Playing);
        }
    }
}

void PauseScreen::update(float deltaTime) {
    (void)deltaTime;
    for (int i = 0; i < static_cast<int>(m_options.size()); ++i) {
        if (m_options[i]) {
            m_options[i]->setFillColor(
                i == m_selectedIndex ? sf::Color::Yellow : sf::Color::White);
        }
    }
}

void PauseScreen::draw(sf::RenderWindow& window) const {
    window.draw(m_overlay);
    if (m_pauseTitle) window.draw(*m_pauseTitle);
    for (const auto& opt : m_options) {
        if (opt) window.draw(*opt);
    }
}
