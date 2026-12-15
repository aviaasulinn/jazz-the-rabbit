#pragma once

#include <SFML/Graphics/Color.hpp>

// Central place for all tunable game constants, grouped by subsystem.
// Everything here is compile-time (constexpr), so there is zero runtime cost.
namespace Constants {

// ---------- Window / Game loop ----------
inline constexpr float WINDOW_WIDTH      = 1200.f;
inline constexpr float WINDOW_HEIGHT     = 900.f;
// The HUD is a solid panel along the bottom of the window, kept OUTSIDE the
// game board: the world is rendered only in PLAY_AREA_HEIGHT above it, so
// gameplay never sits underneath the HUD.
inline constexpr float HUD_HEIGHT        = 70.f;
inline constexpr float PLAY_AREA_HEIGHT  = WINDOW_HEIGHT - HUD_HEIGHT;
inline constexpr unsigned FRAME_RATE_LIMIT = 60;

// Font used for ALL on-screen text. Swap the game font by changing this one
// line (the file must live in resources/fonts/, which is copied next to the exe).
inline constexpr const char* FONT_PATH = "resources/fonts/The Wildeast.ttf";

// ---------- Audio ----------
inline constexpr const char* SOUND_BACKGROUND = "resources/sounds/backGround sound.ogg";
inline constexpr const char* SOUND_JUMP       = "resources/sounds/jump sound.ogg";
inline constexpr const char* SOUND_SHOOT      = "resources/sounds/shooting sound.ogg";
inline constexpr const char* SOUND_HIT        = "resources/sounds/hit.ogg";
inline constexpr const char* SOUND_COIN       = "resources/sounds/selected coin sound.ogg";
inline constexpr const char* SOUND_GAME_OVER  = "resources/sounds/game over sound.ogg";
inline constexpr const char* SOUND_VICTORY    = "resources/sounds/victory sound.ogg";
inline constexpr float MAX_DELTA_TIME    = 0.05f; // clamp to avoid physics tunneling
inline constexpr sf::Color CLEAR_COLOR(64, 128, 255);

// ---------- World / Physics ----------
inline constexpr float TILE_SIZE = 48.f;
inline constexpr float GRAVITY   = 2500.f;

// ---------- Player ----------
inline constexpr float PLAYER_WIDTH  = 80.f;
inline constexpr float PLAYER_HEIGHT = 120.f;
inline constexpr int   PLAYER_INITIAL_LIVES = 5;
inline constexpr float PLAYER_BASE_SPEED            = 450.f;
inline constexpr float PLAYER_CLIMB_SPEED           = 300.f;
inline constexpr float PLAYER_JUMP_VELOCITY         = -1000.f;
inline constexpr float PLAYER_DOUBLE_JUMP_VELOCITY  = -1414.f; // ~sqrt(2)x for 2x height
inline constexpr float PLAYER_DOUBLE_TAP_WINDOW     = 0.25f;
inline constexpr float PLAYER_SHOOT_COOLDOWN        = 0.3f;
inline constexpr float PLAYER_INVULNERABILITY_TIME  = 1.5f;
inline constexpr float PLAYER_RUN_BOOST_THRESHOLD   = 2.f;   // seconds before speed boost
inline constexpr float PLAYER_RUN_BOOST_MULTIPLIER  = 1.5f;
inline constexpr float PLAYER_MUZZLE_OFFSET         = 18.f;  // bullet spawn offset when facing left
// Run animation
inline constexpr float PLAYER_ANIM_FRAME_INTERVAL = 0.10f;
inline constexpr float PLAYER_ANIM_BOB_AMPLITUDE  = 3.f;
// Rotating energy shield visual
inline constexpr float SHIELD_ORBIT_RADIUS = 60.f;
inline constexpr float SHIELD_ORB_SIZE     = 9.f;
inline constexpr int   SHIELD_ORB_COUNT    = 4;
// Shield halo texture (if present): drawn this many times the player's larger
// dimension, centered on the player, so it forms an aura around them.
inline constexpr float SHIELD_HALO_SCALE   = 1.7f;

// ---------- Enemies ----------
inline constexpr float RANDOM_ENEMY_SIZE             = 96.f;
inline constexpr float RANDOM_ENEMY_SPEED            = 100.f;
inline constexpr float RANDOM_ENEMY_CHANGE_INTERVAL  = 2.f;
inline constexpr float RANDOM_ENEMY_SHOOT_INTERVAL   = 2.f;
inline constexpr float RANDOM_ENEMY_FIRST_SHOT_DELAY = 1.5f;

inline constexpr float CHASING_ENEMY_SIZE            = 96.f;
inline constexpr float CHASING_ENEMY_SPEED           = 120.f;
inline constexpr float CHASING_ENEMY_DETECTION_RANGE = 1200.f;
inline constexpr float CHASING_ENEMY_DEAD_ZONE       = 10.f;
// Climbing: a chasing enemy follows the player up/down ladders and ropes.
inline constexpr float CHASING_ENEMY_CLIMB_SPEED     = 130.f;
inline constexpr float CHASING_ENEMY_CLIMB_DEAD_ZONE = 16.f; // vertical "close enough"

// Enemy animation frame intervals (seconds per frame).
inline constexpr float ENEMY_WALK_FRAME_INTERVAL = 0.18f; // walking legs
inline constexpr float ENEMY_FLY_FRAME_INTERVAL  = 0.12f; // wing flap

inline constexpr float FLYING_ENEMY_SIZE      = 64.f;
inline constexpr float FLYING_ENEMY_SPEED     = 80.f;
inline constexpr float FLYING_ENEMY_AMPLITUDE = 75.f;
inline constexpr float FLYING_ENEMY_FREQUENCY = 2.f;

// ---------- Collectibles ----------
inline constexpr float COIN_WIDTH   = 32.f;
inline constexpr float COIN_HEIGHT  = 32.f;
inline constexpr int   COIN_VALUE   = 10;
inline constexpr float CARROT_WIDTH  = 32.f;
inline constexpr float CARROT_HEIGHT = 48.f;
inline constexpr int   CARROT_VALUE  = 25;
inline constexpr float COLLECTIBLE_BOB_AMPLITUDE = 4.5f;
inline constexpr float COLLECTIBLE_BOB_SPEED     = 3.f;
// TNT: a collectible. Picking one up stores a stick of dynamite; pressing the
// throw key (Z) hurls it in the facing direction, and it explodes on impact,
// destroying every enemy within the blast radius.
inline constexpr float TNT_WIDTH  = 40.f;
inline constexpr float TNT_HEIGHT = 40.f;
inline constexpr int   TNT_VALUE  = 50; // small pickup bonus; the real reward is the blast
inline constexpr sf::Color TNT_COLOR(180, 45, 35);        // red crate body
inline constexpr sf::Color TNT_BAND_COLOR(235, 205, 55);  // yellow warning band

// Thrown dynamite (spawned when the player presses Z while holding TNT).
// Launched in a sharp upward arc — a modest forward speed plus a strong upward
// kick, pulled back down by gravity — so it lands a short distance ahead.
inline constexpr float THROWN_TNT_WIDTH    = 34.f;
inline constexpr float THROWN_TNT_HEIGHT   = 34.f;
inline constexpr float THROWN_TNT_VX       = 330.f;   // forward speed (px/s)
inline constexpr float THROWN_TNT_VY       = -820.f;  // initial upward velocity (px/s)
inline constexpr float THROWN_TNT_GRAVITY  = GRAVITY; // fall acceleration (px/s^2)
inline constexpr float THROWN_TNT_LIFETIME = 2.0f;    // air-bursts if it hits nothing
inline constexpr float THROWN_TNT_SPIN     = 540.f;   // visual spin (deg/s)
inline constexpr float TNT_BLAST_RADIUS    = 320.f;   // enemies within this die
inline constexpr float TNT_EXPLOSION_TIME  = 0.45f;   // explosion flash duration (s)
// A blast one-shots normal enemies, but only chips this much off the boss's
// health bar — so dynamite helps the boss fight without trivialising it.
inline constexpr int   TNT_BLAST_DAMAGE    = 5;

// Egg + helper bird: collecting an egg hatches a bird that follows the player
// and auto-fires at nearby enemies.
inline constexpr float EGG_WIDTH  = 34.f;
inline constexpr float EGG_HEIGHT = 42.f;
inline constexpr int   EGG_VALUE  = 25;
inline constexpr sf::Color EGG_COLOR(245, 238, 210);      // cream shell

inline constexpr float BIRD_WIDTH  = 56.f;
inline constexpr float BIRD_HEIGHT = 50.f;
inline constexpr float BIRD_FOLLOW_SPEED   = 650.f;       // px/s toward its hover spot
inline constexpr float BIRD_FOLLOW_OFFSET_X = -70.f;      // hover spot relative to player center
inline constexpr float BIRD_FOLLOW_OFFSET_Y = -85.f;
inline constexpr float BIRD_LIFETIME       = 10.f;        // helper bird flies off after this
inline constexpr float BIRD_SHOOT_COOLDOWN = 1.1f;        // seconds between shots
inline constexpr float BIRD_RANGE          = 650.f;       // only fires at enemies within this
inline constexpr float BIRD_FRAME_INTERVAL = 0.12f;       // wing-flap animation speed
inline constexpr sf::Color BIRD_COLOR(70, 130, 230);      // blue body
inline constexpr sf::Color BIRD_BELLY_COLOR(235, 240, 250);

// ---------- Power-ups ----------
inline constexpr float POWERUP_SIZE      = 48.f;
inline constexpr float SHIELD_DURATION   = 8.f;
inline constexpr float MAGNET_DURATION   = 6.f;
inline constexpr sf::Color SHIELD_COLOR(60, 170, 255);   // blue
inline constexpr sf::Color MAGNET_COLOR(255, 60, 200);   // magenta
inline constexpr float MAGNET_RADIUS     = 300.f;
inline constexpr float MAGNET_PULL_SPEED = 600.f;

// ---------- Projectiles ----------
inline constexpr float PROJECTILE_WIDTH       = 72.f;
inline constexpr float PROJECTILE_HEIGHT      = 28.f;
inline constexpr float PROJECTILE_SPEED       = 900.f;
inline constexpr float PLAYER_BULLET_LIFETIME = 1.5f; // ~1350px range
inline constexpr float ENEMY_BULLET_LIFETIME  = 0.5f; // ~450px range

// ---------- Level mechanics ----------
inline constexpr float TRAMPOLINE_BOUNCE_VELOCITY = -1500.f;
// The level-exit door texture (locked/open) is drawn this much larger than its
// 1x2-tile box, centered over the goal tile with its base resting on it, so it
// reads bigger on screen without changing where the player reaches it.
inline constexpr float DOOR_DRAW_SCALE = 1.7f;
// The trampoline's collision stays one tile, but its sprite is drawn this much
// larger (overflowing upward) so the bounce pad reads bigger on screen.
inline constexpr float TRAMPOLINE_DRAW_SCALE = 1.7f;

// Acid pool ('A'): a non-solid hazard tile that damages the player on contact.
inline constexpr sf::Color ACID_COLOR(120, 220, 70);       // toxic green surface
inline constexpr sf::Color ACID_DARK_COLOR(70, 150, 45);   // darker body
inline constexpr float ACID_FRAME_INTERVAL = 0.15f;        // bubbling animation speed

// Crumbling block ('X'): looks cracked (distinct from a normal wall). It is
// solid until the player steps on it; then it collapses after a short delay and
// reappears a few seconds later.
inline constexpr float CRUMBLE_DELAY   = 0.5f; // seconds from step to collapse
inline constexpr float CRUMBLE_RESPAWN = 3.0f; // seconds gone before it returns
inline constexpr sf::Color CRUMBLE_COLOR(165, 120, 80);        // paler than wall
inline constexpr sf::Color CRUMBLE_CRACK_COLOR(90, 60, 35);    // crack lines
inline constexpr sf::Color CRUMBLE_WARN_COLOR(205, 120, 70);   // tint while shaking

// Fast-travel pipes: speed (px/s) at which the player is whisked from a pipe
// entrance to its paired exit. High enough to feel like a "top speed" dash.
inline constexpr float PIPE_WARP_SPEED = 4000.f;
inline constexpr sf::Color PIPE_COLOR(40, 200, 90);       // pipe body (green)
inline constexpr sf::Color PIPE_RIM_COLOR(20, 130, 55);   // darker rim
// The pipe endpoint texture (black hole) is drawn this much larger than its
// collision tile, centered on it, so the swirl reads clearly on screen. The
// height scale is larger so the portal reads as a tall opening.
inline constexpr float PIPE_DRAW_SCALE        = 1.6f; // width
inline constexpr float PIPE_DRAW_HEIGHT_SCALE = 2.6f; // height (taller portal)
// Lift (px) applied when drawing the portal so it hovers in the air above the
// surface instead of sinking into the platform/wall below its tile.
inline constexpr float PIPE_FLOAT_LIFT        = 70.f;

// ---------- Boss (level 3) ----------
// A single large enemy that takes many hits. Rescue the princess behind it.
inline constexpr float BOSS_WIDTH   = 250.f;
inline constexpr float BOSS_HEIGHT  = 310.f;
inline constexpr float BOSS_SPEED   = 70.f;    // slow advance toward the player
inline constexpr int   BOSS_HEALTH  = 20;      // player bullets needed to defeat
inline constexpr float BOSS_SHOOT_INTERVAL   = 1.3f;
inline constexpr float BOSS_FIRST_SHOT_DELAY = 1.5f;
inline constexpr float BOSS_HIT_FLASH        = 0.10f; // white flash on each hit
inline constexpr float BOSS_TELEGRAPH_TIME   = 0.35f; // muzzle wind-up before a shot
// The boss stays near the princess: it advances toward the player but never
// wanders more than this (px) from its spawn, so it keeps guarding her.
inline constexpr float BOSS_PATROL_RANGE     = 220.f;
// Escape move: when the player gets within BOSS_FLEE_DISTANCE, the boss leaps
// up and away to flee, no more often than every BOSS_JUMP_INTERVAL seconds.
inline constexpr float BOSS_JUMP_VELOCITY    = -1100.f; // upward leap (~5 tiles)
inline constexpr float BOSS_FLEE_DISTANCE    = 300.f;
inline constexpr float BOSS_JUMP_INTERVAL    = 2.5f;
inline constexpr float BOSS_FRAME_INTERVAL   = 0.20f;   // body animation speed
inline constexpr float BOSS_THROW_POSE_TIME  = 0.40f;   // hold the throw frame this long

// Boss bomb: the boss lobs one toward the player every BOSS_BOMB_INTERVAL. It
// arcs under gravity and explodes on hitting the floor/player (or when its fuse
// runs out), hurting the player if they're within the blast radius.
inline constexpr float BOSS_BOMB_WIDTH          = 46.f;
inline constexpr float BOSS_BOMB_HEIGHT         = 46.f;
inline constexpr float BOSS_BOMB_VX             = 620.f;   // forward throw speed (farther)
inline constexpr float BOSS_BOMB_VY             = -740.f;  // initial upward kick
inline constexpr float BOSS_BOMB_GRAVITY        = GRAVITY;
inline constexpr float BOSS_BOMB_SPIN           = 300.f;   // deg/s
inline constexpr float BOSS_BOMB_LIFETIME       = 4.0f;    // air-bursts if it hits nothing
inline constexpr float BOSS_BOMB_INTERVAL       = 2.5f;    // seconds between throws
inline constexpr float BOSS_BOMB_BLAST_RADIUS   = 150.f;   // player hurt within this
inline constexpr float BOSS_BOMB_EXPLOSION_TIME = 0.5f;    // explosion sprite duration (s)
inline constexpr sf::Color BOSS_COLOR(95, 45, 125);    // purple ogre body
inline constexpr sf::Color BOSS_COLOR_DARK(60, 25, 80);
inline constexpr sf::Color BOSS_EYE_COLOR(255, 220, 40);

// Princess (level-3 rescue target): reaching her after the boss falls wins.
inline constexpr float PRINCESS_WIDTH  = 96.f;
inline constexpr float PRINCESS_HEIGHT = 168.f;
inline constexpr sf::Color PRINCESS_DRESS(240, 110, 185);
inline constexpr sf::Color PRINCESS_SKIN(250, 215, 185);
inline constexpr sf::Color PRINCESS_CROWN(255, 210, 55);

} // namespace Constants
