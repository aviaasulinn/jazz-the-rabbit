#pragma once

#include "GameState.h"
#include "Screen.h"
#include <functional>
#include <memory>
#include <unordered_map>

// Factory responsible for creating the Screen (state) object associated with
// each GameState. All concrete screen construction lives here, so the rest of
// the game never names a concrete screen type — it only asks the factory for
// "the screen for this state".
//
// Creators are stored in a registry keyed by GameState. Adding a new state is
// done by registering a creator (Open/Closed principle): no existing code needs
// to change.
class StateFactory {
public:
    // A creator builds one fresh screen instance on demand.
    using Creator = std::function<std::unique_ptr<Screen>()>;

    // Registers the built-in states (Menu, Help, Paused, GameOver, Victory).
    StateFactory();

    // Register or override the creator for a given state.
    void registerState(GameState state, Creator creator);

    // Create the screen for a single state, or nullptr if none is registered.
    std::unique_ptr<Screen> create(GameState state) const;

    // Build one screen instance for every registered state.
    std::unordered_map<GameState, std::unique_ptr<Screen>> createAll() const;

private:
    std::unordered_map<GameState, Creator> m_creators;
};
