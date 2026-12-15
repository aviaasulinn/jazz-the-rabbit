#include "StateFactory.h"
#include "MenuScreen.h"
#include "HelpScreen.h"
#include "PlayScreen.h"
#include "PauseScreen.h"
#include "GameOverScreen.h"
#include "VictoryScreen.h"

StateFactory::StateFactory() {
    registerState(GameState::Menu,     [] { return std::make_unique<MenuScreen>(); });
    registerState(GameState::Help,     [] { return std::make_unique<HelpScreen>(); });
    registerState(GameState::Playing,  [] { return std::make_unique<PlayScreen>(); });
    registerState(GameState::Paused,   [] { return std::make_unique<PauseScreen>(); });
    registerState(GameState::GameOver, [] { return std::make_unique<GameOverScreen>(); });
    registerState(GameState::Victory,  [] { return std::make_unique<VictoryScreen>(); });
}

void StateFactory::registerState(GameState state, Creator creator) {
    m_creators[state] = std::move(creator);
}

std::unique_ptr<Screen> StateFactory::create(GameState state) const {
    auto it = m_creators.find(state);
    if (it == m_creators.end()) return nullptr;
    return it->second();
}

std::unordered_map<GameState, std::unique_ptr<Screen>> StateFactory::createAll() const {
    std::unordered_map<GameState, std::unique_ptr<Screen>> screens;
    for (const auto& [state, creator] : m_creators)
        screens[state] = creator();
    return screens;
}
