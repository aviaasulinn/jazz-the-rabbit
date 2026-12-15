#pragma once

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

// Bottom-of-screen overlay shown while playing: a lives meter, the coin
// count, and chips for any active temporary power-ups. Drawn in screen
// coordinates (not through the scrolling camera).
class HUD {
public:
    HUD();

    // One active power-up to display: its label, color, and seconds left.
    struct PowerUpInfo {
        std::string name;
        sf::Color color;
        float timeLeft;
    };

    void draw(sf::RenderWindow& window,
              int lives, int maxLives, int coins, int tnt,
              const std::vector<PowerUpInfo>& activePowerUps) const;

    // Draw a centered objective banner near the top of the screen (e.g. the
    // level-3 "defeat the guardian" / "reach the princess" prompts).
    void drawObjective(sf::RenderWindow& window, const std::string& text) const;

private:
    const sf::Font* m_font = nullptr; // owned by ResourceManager's cache

    // Optional HUD icon textures (null -> fall back to drawn shapes). All are
    // owned by ResourceManager's cache.
    // Full life-meter image per life count: m_lifeTex[n] = "<n> life.png".
    static constexpr int kMaxLifeTex = 6; // covers 0..5 lives
    const sf::Texture* m_lifeTex[kMaxLifeTex] = {};
    const sf::Texture* m_coinTex   = nullptr;
    const sf::Texture* m_tntTex    = nullptr;
    const sf::Texture* m_shieldTex = nullptr;
    const sf::Texture* m_magnetTex = nullptr;
};
