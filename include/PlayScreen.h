#pragma once

#include "Screen.h"
#include "LevelManager.h"
#include "ScoreManager.h"
#include "HUD.h"

// The actual gameplay state, modelled as a Screen like every other state.
// Owns the level progression, the score, and the HUD, and drives the play
// loop: input -> update -> draw. It requests transitions to:
//   * Paused   when the player presses Escape,
//   * GameOver when the player runs out of lives,
//   * Victory  when the last level is completed.
class PlayScreen : public Screen {
public:
    PlayScreen();

    void handleEvent(const sf::Event& event, sf::RenderWindow& window) override;
    void update(float deltaTime) override;
    void draw(sf::RenderWindow& window) const override;

    // Start a brand-new run: (re)load the levels from disk and reset the score.
    // Called when entering Playing from the menu (not when resuming from pause).
    void startNewGame();

    // Current score, used to populate the GameOver / Victory screens.
    int getScore() const;

private:
    // Draw the bottom HUD (lives, coins, active power-ups).
    void drawHUD(sf::RenderWindow& window) const;

    LevelManager m_levelManager;
    ScoreManager m_scoreManager;
    HUD m_hud;
};
