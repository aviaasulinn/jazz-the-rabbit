#pragma once

#include <SFML/Audio.hpp>
#include <memory>
#include <string>
#include <vector>

// Central audio: one streamed background-music track plus fire-and-forget sound
// effects. Everything here obeys SFML's global volume, so the menu's mute toggle
// (sf::Listener::setGlobalVolume) silences music and effects alike.
class AudioManager {
public:
    static AudioManager& instance();

    // Play a short sound effect (loaded into memory, cached by ResourceManager).
    // Overlapping calls layer, so rapid coins/jumps all sound. Missing file = no-op.
    void playSound(const std::string& file);

    // Start streamed background music, replacing any current track. Missing file
    // leaves the current music untouched.
    void playMusic(const std::string& file, bool loop = true);
    void stopMusic();
    bool isMusicPlaying() const;

private:
    AudioManager() = default;

    std::vector<std::unique_ptr<sf::Sound>> m_sounds; // active effect instances
    std::unique_ptr<sf::Music> m_music;               // current background track
};
