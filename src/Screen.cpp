#include "Screen.h"

Screen::Screen() {}

GameState Screen::getNextState() const { return m_nextState; }
bool Screen::wantsTransition() const { return m_transition; }
void Screen::resetTransition() { m_transition = false; }
void Screen::requestTransition(GameState nextState) {
    m_nextState = nextState;
    m_transition = true;
}
