#pragma once

#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <unordered_map>

// Singleton that loads and caches textures, fonts, and sound buffers.
// Usage: ResourceManager::instance().getTexture("player.png");
class ResourceManager {
public:
    // Delete copy/move to enforce singleton
    ResourceManager(const ResourceManager&) = delete;
    ResourceManager& operator=(const ResourceManager&) = delete;

    // Access the single instance
    static ResourceManager& instance();

    // Load & cache a texture, returns reference to cached texture
    sf::Texture& getTexture(const std::string& filename);

    // Load & cache a font
    sf::Font& getFont(const std::string& filename);

    // Load & cache a sound buffer
    sf::SoundBuffer& getSoundBuffer(const std::string& filename);

private:
    ResourceManager() = default;

    // Generic load-and-cache: all three resource types share the exact same
    // flow (cache lookup -> load from disk -> cache insert), differing only in
    // the stored type, so one template serves them all. Missing files throw
    // *before* SFML tries to load, so callers' try/catch fallbacks (optional
    // textures, etc.) work without SFML printing errors to the console.
    template <typename Resource>
    Resource& getOrLoad(std::unordered_map<std::string, Resource>& cache,
                        const std::string& filename) {
        auto it = cache.find(filename);
        if (it != cache.end())
            return it->second;

        if (!std::filesystem::exists(filename))
            throw std::runtime_error("Resource file not found: " + filename);

        Resource resource;
        // sf::Font calls its loader openFromFile; the rest use loadFromFile.
        bool loaded;
        if constexpr (std::is_same_v<Resource, sf::Font>)
            loaded = resource.openFromFile(filename);
        else
            loaded = resource.loadFromFile(filename);
        if (!loaded)
            throw std::runtime_error("Failed to load resource: " + filename);

        auto [inserted, success] = cache.try_emplace(filename, std::move(resource));
        return inserted->second;
    }

    std::unordered_map<std::string, sf::Texture> m_textures;
    std::unordered_map<std::string, sf::Font> m_fonts;
    std::unordered_map<std::string, sf::SoundBuffer> m_soundBuffers;
};
