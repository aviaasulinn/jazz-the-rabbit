#include "ScoreManager.h"

void ScoreManager::addPoints(int points) { m_currentScore += points; }
void ScoreManager::addCoin() { ++m_coins; }
void ScoreManager::resetScore() { m_currentScore = 0; m_coins = 0; }
int ScoreManager::getCurrentScore() const { return m_currentScore; }
int ScoreManager::getCoins() const { return m_coins; }
