#include "MenuScreen.h"
#include "ResourceManager.h"
#include "Constants.h"
#include <SFML/Audio/Listener.hpp>

MenuScreen::MenuScreen() {
    try {
        // Full-screen menu background, scaled to fill the window.
        auto& bg = ResourceManager::instance()
            .getTexture("resources/textures/background/start backGround.png");
        m_background = std::make_unique<sf::Sprite>(bg);
        sf::Vector2u ts = bg.getSize();
        m_background->setScale(
            {Constants::WINDOW_WIDTH / static_cast<float>(ts.x),
             Constants::WINDOW_HEIGHT / static_cast<float>(ts.y)});
    } catch (...) {
        // Background missing - the menu just draws on the cleared color.
    }

    try {
        auto& font = ResourceManager::instance().getFont(Constants::FONT_PATH);
        // No title text: the background image already shows the game's logo.

        // Center each label inside its wooden box. The box centers were
        // measured from the background image (in window coordinates): they sit
        // at x~585 and are stacked ~98px apart.
        auto centerIn = [](sf::Text& t, float cx, float cy) {
            sf::FloatRect b = t.getLocalBounds();
            t.setOrigin({b.position.x + b.size.x / 2.f,
                         b.position.y + b.size.y / 2.f});
            t.setPosition({cx, cy});
        };

        auto play = std::make_unique<sf::Text>(font, "Play", 48);
        play->setFillColor(sf::Color::Yellow);
        centerIn(*play, 605.f, 471.f);
        m_menuItems.push_back(std::move(play));

        auto help = std::make_unique<sf::Text>(font, "Help", 48);
        help->setFillColor(sf::Color::White);
        centerIn(*help, 605.f, 569.f);
        m_menuItems.push_back(std::move(help));

        auto exit_item = std::make_unique<sf::Text>(font, "Exit", 48);
        exit_item->setFillColor(sf::Color::White);
        centerIn(*exit_item, 605.f, 666.f);
        m_menuItems.push_back(std::move(exit_item));

        // Mute toggle text — a fallback shown only if the icon textures below
        // are missing. Its string is set by updateSoundIcon().
        m_soundLabel = std::make_unique<sf::Text>(font, "Sound: On", 34);
        m_soundLabel->setOutlineColor(sf::Color(0, 0, 0, 220));
        m_soundLabel->setOutlineThickness(3.f);
        m_soundLabel->setPosition({30.f, 25.f});
    } catch (...) {
        // Font not found - menu text won't display but won't crash
    }

    // Mute toggle: reflect the real global mute state, load the icon textures,
    // and build the on-screen sound button (icon preferred, text as fallback).
    m_muted = (sf::Listener::getGlobalVolume() <= 0.f);
    auto tryTex = [](const char* p) -> const sf::Texture* {
        try { return &ResourceManager::instance().getTexture(p); }
        catch (...) { return nullptr; }
    };
    m_unmuteTex = tryTex("resources/textures/HUD/unmute.png");
    m_muteTex   = tryTex("resources/textures/HUD/mute.png");
    if (m_unmuteTex || m_muteTex) {
        m_soundSprite = std::make_unique<sf::Sprite>(
            *(m_unmuteTex ? m_unmuteTex : m_muteTex));
        m_soundSprite->setPosition({30.f, 25.f});
    }
    updateSoundIcon();
}

void MenuScreen::handleEvent(const sf::Event& event, sf::RenderWindow& window) {
    if (auto* key = event.getIf<sf::Event::KeyPressed>()) {
        if (key->code == sf::Keyboard::Key::Up) {
            if (m_selectedIndex > 0) --m_selectedIndex;
        } else if (key->code == sf::Keyboard::Key::Down) {
            if (m_selectedIndex < static_cast<int>(m_menuItems.size()) - 1)
                ++m_selectedIndex;
        } else if (key->code == sf::Keyboard::Key::Enter) {
            activateSelected(window);
        }
        // Note: the 'M' mute key is handled globally in Game::processEvents.
    } else if (auto* move = event.getIf<sf::Event::MouseMoved>()) {
        // Highlight the item under the cursor
        sf::Vector2f mousePos(static_cast<float>(move->position.x),
                              static_cast<float>(move->position.y));
        for (int i = 0; i < static_cast<int>(m_menuItems.size()); ++i) {
            if (m_menuItems[i] && m_menuItems[i]->getGlobalBounds().contains(mousePos)) {
                m_selectedIndex = i;
                break;
            }
        }
    } else if (auto* click = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (click->button == sf::Mouse::Button::Left) {
            sf::Vector2f mousePos(static_cast<float>(click->position.x),
                                  static_cast<float>(click->position.y));
            // Mute toggle first (it's outside the menu-item list).
            bool onSound = m_soundSprite
                ? m_soundSprite->getGlobalBounds().contains(mousePos)
                : (m_soundLabel && m_soundLabel->getGlobalBounds().contains(mousePos));
            if (onSound) {
                toggleMute();
                return;
            }
            for (int i = 0; i < static_cast<int>(m_menuItems.size()); ++i) {
                if (m_menuItems[i] && m_menuItems[i]->getGlobalBounds().contains(mousePos)) {
                    m_selectedIndex = i;
                    activateSelected(window);
                    break;
                }
            }
        }
    }
}

void MenuScreen::activateSelected(sf::RenderWindow& window) {
    switch (m_selectedIndex) {
        case 0: requestTransition(GameState::Playing); break;
        case 1: requestTransition(GameState::Help); break;
        case 2: window.close(); break;
    }
}

void MenuScreen::toggleMute() {
    m_muted = !m_muted;
    // 0 silences every sound/music; 100 is SFML's default full volume.
    sf::Listener::setGlobalVolume(m_muted ? 0.f : 100.f);
    updateSoundIcon();
}

void MenuScreen::updateSoundIcon() {
    // Pick the icon for the current state (fall back to whichever exists).
    const sf::Texture* tex = m_muted ? m_muteTex : m_unmuteTex;
    if (!tex) tex = m_muted ? m_unmuteTex : m_muteTex;
    if (m_soundSprite && tex) {
        constexpr float iconSize = 56.f; // on-screen size in px
        sf::Vector2u ts = tex->getSize();
        m_soundSprite->setTexture(*tex, /*resetRect=*/true);
        m_soundSprite->setScale({iconSize / static_cast<float>(ts.x),
                                 iconSize / static_cast<float>(ts.y)});
    }
    if (m_soundLabel)
        m_soundLabel->setString(m_muted ? "Sound: Off" : "Sound: On");
}

void MenuScreen::update(float deltaTime) {
    (void)deltaTime;
    // Keep the icon in sync with the global mute state, which can change from
    // any screen via the 'M' key (handled in Game::processEvents).
    bool muted = (sf::Listener::getGlobalVolume() <= 0.f);
    if (muted != m_muted) {
        m_muted = muted;
        updateSoundIcon();
    }
    for (int i = 0; i < static_cast<int>(m_menuItems.size()); ++i) {
        if (m_menuItems[i]) {
            m_menuItems[i]->setFillColor(
                i == m_selectedIndex ? sf::Color::Yellow : sf::Color::White);
        }
    }
    if (m_soundLabel)
        m_soundLabel->setFillColor(m_muted ? sf::Color(230, 90, 90)
                                           : sf::Color::White);
}

void MenuScreen::draw(sf::RenderWindow& window) const {
    if (m_background) window.draw(*m_background);
    // Sound button: icon if available, else the text fallback.
    if (m_soundSprite) window.draw(*m_soundSprite);
    else if (m_soundLabel) window.draw(*m_soundLabel);
    for (const auto& item : m_menuItems) {
        if (item) window.draw(*item);
    }
}
