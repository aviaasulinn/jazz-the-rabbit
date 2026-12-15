#include "AudioManager.h"
#include "ResourceManager.h"
#include <filesystem>
#include <vector>

AudioManager& AudioManager::instance() {
    static AudioManager inst;
    return inst;
}

void AudioManager::playSound(const std::string& file) {
    try {
        auto& buffer = ResourceManager::instance().getSoundBuffer(file);
        // Drop finished effects so the list doesn't grow without bound.
        std::erase_if(m_sounds, [](const std::unique_ptr<sf::Sound>& s) {
            return s->getStatus() == sf::Sound::Status::Stopped;
        });
        auto sound = std::make_unique<sf::Sound>(buffer);
        sound->play();
        m_sounds.push_back(std::move(sound));
    } catch (...) {
        // Missing sound file - stay silent.
    }
}

void AudioManager::playMusic(const std::string& file, bool loop) {
    // Check existence first so a missing track fails silently instead of SFML
    // printing an error to the console.
    if (!std::filesystem::exists(file)) return; // missing - keep any current track
    auto music = std::make_unique<sf::Music>();
    if (!music->openFromFile(file)) return;
    music->setLooping(loop);
    music->play();
    m_music = std::move(music);
}

void AudioManager::stopMusic() {
    if (m_music) m_music->stop();
}

bool AudioManager::isMusicPlaying() const {
    return m_music && m_music->getStatus() == sf::Music::Status::Playing;
}
