#include "ResourceManager.h"

ResourceManager& ResourceManager::instance() {
    static ResourceManager inst;
    return inst;
}

// The three public getters all delegate to the getOrLoad template (see the
// header), each with its own cache.

sf::Texture& ResourceManager::getTexture(const std::string& filename) {
    return getOrLoad(m_textures, filename);
}

sf::Font& ResourceManager::getFont(const std::string& filename) {
    return getOrLoad(m_fonts, filename);
}

sf::SoundBuffer& ResourceManager::getSoundBuffer(const std::string& filename) {
    return getOrLoad(m_soundBuffers, filename);
}
