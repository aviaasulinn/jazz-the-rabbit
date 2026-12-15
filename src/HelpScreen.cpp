#include "HelpScreen.h"
#include "ResourceManager.h"
#include "Constants.h"

HelpScreen::HelpScreen() {
    try {
        auto& font = ResourceManager::instance().getFont(Constants::FONT_PATH);
        m_title = std::make_unique<sf::Text>(font, "How to Play", 72);
        m_title->setFillColor(sf::Color::White);
        m_title->setPosition({330.f, 75.f});

        m_instructions = std::make_unique<sf::Text>(font,
            "Move:  Arrow Keys (Left / Right)\n"
            "Jump:  Space or Up   -   tap twice for a double jump\n"
            "Climb ladders & ropes:  Up / Down\n"
            "Shoot:  X      Throw dynamite:  Z\n"
            "Mute sound:  M      Pause:  Escape\n"
            "\n"
            "Collect ALL coins to open the exit door, then reach it.\n"
            "Carrots restore a life.\n"
            "Shoot enemies to defeat them - touching them hurts you!\n"
            "Power-ups:  Shield protects you,  Magnet pulls in coins.\n"
            "Eggs hatch a helper bird that fires at enemies.\n"
            "Trampolines bounce you high; green pipes warp you across.\n"
            "Final level: defeat the boss to rescue the princess!", 30);
        m_instructions->setFillColor(sf::Color::White);
        m_instructions->setPosition({120.f, 200.f});

        m_backPrompt = std::make_unique<sf::Text>(font, "Press Escape to go back", 30);
        m_backPrompt->setFillColor(sf::Color(200, 200, 200));
        m_backPrompt->setPosition({375.f, 780.f});
    } catch (...) {}
}

void HelpScreen::handleEvent(const sf::Event& event, sf::RenderWindow& window) {
    (void)window;
    if (auto* key = event.getIf<sf::Event::KeyPressed>()) {
        if (key->code == sf::Keyboard::Key::Escape) {
            requestTransition(GameState::Menu);
        }
    }
}

void HelpScreen::update(float deltaTime) { (void)deltaTime; }

void HelpScreen::draw(sf::RenderWindow& window) const {
    if (m_title) window.draw(*m_title);
    if (m_instructions) window.draw(*m_instructions);
    if (m_backPrompt) window.draw(*m_backPrompt);
}
