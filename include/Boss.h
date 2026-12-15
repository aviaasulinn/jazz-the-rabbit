#pragma once

#include "Enemy.h"
#include "Constants.h"
#include <memory>

class Player;
class BossBomb; // returned by tryThrowBomb

// The level-3 boss: a single large enemy that guards the princess. It soaks up
// many player bullets (BOSS_HEALTH) before it is defeated, slowly advances
// toward the player, and lobs a bomb every few seconds. Defeating it rescues
// the princess and wins the game.
class Boss : public Enemy {
public:
    explicit Boss(const sf::Vector2f& position);

    void update(float deltaTime) override;
    void draw(sf::RenderWindow& window) const override;

    // The boss aims at and slowly chases the player.
    void setTarget(const Player* target);

    // Soak up `damage` health and flash white. Returns true only on the hit
    // that brings health to zero (i.e. when it is actually defeated).
    bool absorbHit(int damage = 1) override;

    // Every BOSS_BOMB_INTERVAL seconds, returns a bomb thrown toward the player
    // (and shows the throw pose). Otherwise nullptr. Called by the Level.
    std::unique_ptr<BossBomb> tryThrowBomb();

private:
    const Player* m_target = nullptr;
    float m_homeX = 0.f;  // spawn x; the boss patrols within BOSS_PATROL_RANGE of it
    int   m_health = Constants::BOSS_HEALTH;
    int   m_maxHealth = Constants::BOSS_HEALTH;
    float m_bombCooldown = Constants::BOSS_FIRST_SHOT_DELAY; // time until next throw
    float m_throwPoseTimer = 0.f; // shows the throw frame while > 0
    float m_jumpCooldown = Constants::BOSS_JUMP_INTERVAL; // time until next flee leap
    float m_flashTimer = 0.f; // white hit-flash countdown
};
