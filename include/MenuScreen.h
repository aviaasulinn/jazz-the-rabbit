#pragma once

#include "Screen.h"
#include <vector>
#include <memory>

// The main menu screen with title and selectable options.
class MenuScreen : public Screen {
public:
    MenuScreen();

    void handleEvent(const sf::Event& event, sf::RenderWindow& window) override;
    void update(float deltaTime) override;
    void draw(sf::RenderWindow& window) const override;

private:
    // Trigger the action for the currently selected item (Enter / mouse click)
    void activateSelected(sf::RenderWindow& window);

    // Toggle the game's global mute (bound to the on-screen sound button; the
    // 'M' key is handled globally in Game). Uses SFML's global volume.
    void toggleMute();
    // Refresh the sound button's icon/label to match m_muted.
    void updateSoundIcon();

    std::unique_ptr<sf::Sprite> m_background; // full-screen menu backdrop
    std::vector<std::unique_ptr<sf::Text>> m_menuItems; // e.g. Play, Help, Exit
    int m_selectedIndex = 0;

    // On-screen mute toggle (top-left corner). Prefers the icon sprite; falls
    // back to the text label if the mute/unmute textures are missing.
    std::unique_ptr<sf::Text> m_soundLabel;
    std::unique_ptr<sf::Sprite> m_soundSprite;
    const sf::Texture* m_muteTex = nullptr;   // shown while muted (speaker off)
    const sf::Texture* m_unmuteTex = nullptr; // shown while sound is on
    bool m_muted = false;
};
