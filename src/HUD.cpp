#include "HUD.h"
#include "ResourceManager.h"
#include "Constants.h"
#include <string>
#include <algorithm>

HUD::HUD() {
    try {
        m_font = &ResourceManager::instance().getFont(Constants::FONT_PATH);
    } catch (...) {
        // No font available — text parts are skipped, shapes still drawn.
    }

    // Optional HUD icons. Any that fail to load stay null and the matching
    // element falls back to its drawn-shape version.
    auto tryTex = [](const char* path) -> const sf::Texture* {
        try { return &ResourceManager::instance().getTexture(path); }
        catch (...) { return nullptr; }
    };
    for (int i = 0; i < kMaxLifeTex; ++i) {
        std::string path = "resources/textures/HUD/" + std::to_string(i) + " life.png";
        m_lifeTex[i] = tryTex(path.c_str());
    }
    m_coinTex   = tryTex("resources/textures/items/coin/coin.png");
    m_tntTex    = tryTex("resources/textures/items/powerups/tnt.png");
    m_shieldTex = tryTex("resources/textures/items/powerups/shield.png");
    m_magnetTex = tryTex("resources/textures/items/powerups/magnet.png");
}

void HUD::drawObjective(sf::RenderWindow& window, const std::string& text) const {
    if (!m_font) return;
    sf::Text label(*m_font, text, 28);
    label.setFillColor(sf::Color(255, 240, 180));
    label.setOutlineColor(sf::Color(0, 0, 0, 220));
    label.setOutlineThickness(3.f);
    sf::FloatRect b = label.getLocalBounds();
    label.setPosition({(Constants::WINDOW_WIDTH - b.size.x) / 2.f - b.position.x, 22.f});
    window.draw(label);
}

// Draw a texture centered at `center`, scaled to fit a `sizePx` square.
static void drawIcon(sf::RenderWindow& window, const sf::Texture& tex,
                     sf::Vector2f center, float sizePx, sf::Color tint = sf::Color::White) {
    sf::Sprite sprite(tex);
    sf::Vector2u ts = tex.getSize();
    sprite.setOrigin({ts.x / 2.f, ts.y / 2.f});
    sprite.setScale({sizePx / static_cast<float>(ts.x),
                     sizePx / static_cast<float>(ts.y)});
    sprite.setPosition(center);
    sprite.setColor(tint);
    window.draw(sprite);
}

void HUD::draw(sf::RenderWindow& window, int lives, int maxLives, int coins,
               int tnt, const std::vector<PowerUpInfo>& activePowerUps) const {
    constexpr float barHeight = Constants::HUD_HEIGHT;
    const float barY = Constants::WINDOW_HEIGHT - barHeight;
    const float midY = barY + barHeight / 2.f;

    // ---- HUD panel ----
    // A solid (opaque) panel that sits in its own strip below the game board,
    // separated from it by a bright top border — not a translucent overlay
    // floating over gameplay.
    sf::RectangleShape bar({Constants::WINDOW_WIDTH, barHeight});
    bar.setPosition({0.f, barY});
    bar.setFillColor(sf::Color(22, 22, 32));
    window.draw(bar);

    sf::RectangleShape border({Constants::WINDOW_WIDTH, 3.f});
    border.setPosition({0.f, barY});
    border.setFillColor(sf::Color(90, 90, 110));
    window.draw(border);

    // ---- Lives meter (left): a single image picked by the current life count ----
    constexpr float heartRadius = 14.f;
    constexpr float heartSpacing = 38.f;
    constexpr float heartsStartX = 30.f;
    float livesRight = heartsStartX; // x where the meter ends (for the coin)

    int lifeIdx = std::clamp(lives, 0, kMaxLifeTex - 1);
    if (m_lifeTex[lifeIdx]) {
        const sf::Texture* tex = m_lifeTex[lifeIdx];
        sf::Vector2u ts = tex->getSize();
        float targetH = barHeight - 18.f;
        float scale = targetH / static_cast<float>(ts.y);
        sf::Sprite meter(*tex);
        meter.setScale({scale, scale});
        meter.setPosition({heartsStartX, barY + (barHeight - targetH) / 2.f});
        window.draw(meter);
        livesRight = heartsStartX + static_cast<float>(ts.x) * scale;
    } else {
        // Fallback: one heart circle per life, dimmed once lost.
        for (int i = 0; i < maxLives; ++i) {
            sf::CircleShape heart(heartRadius);
            heart.setOrigin({heartRadius, heartRadius});
            heart.setPosition({heartsStartX + heartRadius + i * heartSpacing, midY});
            if (i < lives) {
                heart.setFillColor(sf::Color(230, 50, 50));
                heart.setOutlineColor(sf::Color(255, 150, 150));
            } else {
                heart.setFillColor(sf::Color(55, 55, 55));
                heart.setOutlineColor(sf::Color(100, 100, 100));
            }
            heart.setOutlineThickness(2.f);
            window.draw(heart);
        }
        livesRight = heartsStartX + maxLives * heartSpacing;
    }

    // ---- Coin count (after the lives meter) ----
    constexpr float coinRadius = 14.f;
    float coinX = livesRight + 50.f;
    if (m_coinTex) {
        drawIcon(window, *m_coinTex, {coinX, midY}, coinRadius * 2.f);
    } else {
        sf::CircleShape coinIcon(coinRadius);
        coinIcon.setOrigin({coinRadius, coinRadius});
        coinIcon.setPosition({coinX, midY});
        coinIcon.setFillColor(sf::Color(255, 210, 40));
        coinIcon.setOutlineColor(sf::Color(200, 140, 0));
        coinIcon.setOutlineThickness(2.f);
        window.draw(coinIcon);
    }

    if (m_font) {
        sf::Text coinText(*m_font, "x " + std::to_string(coins), 28);
        coinText.setFillColor(sf::Color::White);
        coinText.setPosition({coinX + 22.f, barY + 18.f});
        window.draw(coinText);
    }

    // ---- Dynamite count (after the coins): the dynamite icon + "x N" ----
    constexpr float tntSize = 34.f;
    float tntX = coinX + 110.f;
    if (m_tntTex) {
        drawIcon(window, *m_tntTex, {tntX, midY}, tntSize);
    } else {
        // Fallback: a small red TNT crate with a yellow warning band.
        constexpr float crateSize = 26.f;
        sf::RectangleShape tntIcon({crateSize, crateSize});
        tntIcon.setOrigin({crateSize / 2.f, crateSize / 2.f});
        tntIcon.setPosition({tntX, midY});
        tntIcon.setFillColor(Constants::TNT_COLOR);
        tntIcon.setOutlineColor(sf::Color(90, 20, 15));
        tntIcon.setOutlineThickness(2.f);
        window.draw(tntIcon);
        sf::RectangleShape tntBand({crateSize, crateSize * 0.34f});
        tntBand.setOrigin({crateSize / 2.f, crateSize * 0.17f});
        tntBand.setPosition({tntX, midY});
        tntBand.setFillColor(Constants::TNT_BAND_COLOR);
        window.draw(tntBand);
    }

    if (m_font) {
        sf::Text tntText(*m_font, "x " + std::to_string(tnt), 28);
        tntText.setFillColor(sf::Color::White);
        tntText.setPosition({tntX + 22.f, barY + 18.f});
        window.draw(tntText);
    }

    // ---- Active power-ups (right side, packed from the right edge) ----
    // Just the power-up sprite + a seconds countdown — no surrounding chip.
    constexpr float puIconSize = 52.f;   // larger so the sprite reads clearly
    constexpr float puFontSize = 28.f;
    constexpr float iconTextGap = 8.f;   // sprite -> "Ns" spacing
    constexpr float itemGap = 28.f;      // spacing between two power-ups
    float rightX = Constants::WINDOW_WIDTH - 30.f;
    for (const auto& pu : activePowerUps) {
        // Pick the matching power-up icon, if its texture is loaded.
        const sf::Texture* icon = nullptr;
        if (pu.name == "Shield") icon = m_shieldTex;
        else if (pu.name == "Magnet") icon = m_magnetTex;

        // Round remaining time up to whole seconds. With an icon we only need
        // the time ("5s"); without one, include the name ("Shield 5s").
        int secs = static_cast<int>(pu.timeLeft) + 1;
        std::string text = icon ? (std::to_string(secs) + "s")
                                : (pu.name + " " + std::to_string(secs) + "s");

        // Measure the label so the (sprite + text) group can be right-aligned.
        float textW = 0.f;
        if (m_font) {
            sf::Text measure(*m_font, text, static_cast<unsigned>(puFontSize));
            textW = measure.getLocalBounds().size.x;
        }
        float groupW = (icon ? puIconSize + iconTextGap : 0.f) + textW;
        float leftX = rightX - groupW;

        if (icon)
            drawIcon(window, *icon, {leftX + puIconSize / 2.f, midY}, puIconSize);

        if (m_font) {
            sf::Text label(*m_font, text, static_cast<unsigned>(puFontSize));
            label.setFillColor(sf::Color::White);
            sf::FloatRect b = label.getLocalBounds();
            float tx = leftX + (icon ? puIconSize + iconTextGap : 0.f);
            // Vertically center the text on the panel's mid-line.
            label.setPosition({tx, midY - (b.position.y + b.size.y / 2.f)});
            window.draw(label);
        }

        rightX = leftX - itemGap;
    }
}
