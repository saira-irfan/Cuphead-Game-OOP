/*
 * Cuphead Clone - OOP Final Project
 * Game.h - Main game class header
 * 
 * This file contains the core Game class that manages the game loop,
 * rendering, and overall game state management.
 */

#ifndef GAME_H
#define GAME_H

#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <memory>
#include <vector>
#include <string>

// Forward declarations
class Player;
class Level;
class Menu;
class ScoreManager;
class GameStateManager;

// Game states enumeration
enum class GameState {
    MAIN_MENU,
    CHARACTER_SELECT,
    OVERWORLD,
    PLAYING_LEVEL,
    BOSS_FIGHT,
    PAUSED,
    GAME_OVER,
    VICTORY
};

// Screen constants
const int SCREEN_WIDTH = 1136;
const int SCREEN_HEIGHT = 896;

class Game {
private:
    sf::RenderWindow window;
    sf::Music backgroundMusic;
    
    GameState currentState;
    GameState previousState;
    
    std::unique_ptr<Player> player;
    std::unique_ptr<Level> currentLevel;
    std::unique_ptr<Menu> menu;
    std::unique_ptr<ScoreManager> scoreManager;
    std::unique_ptr<GameStateManager> stateManager;
    
    sf::Clock gameClock;
    sf::Clock deltaClock;
    float deltaTime;
    
    bool isRunning;
    bool isPaused;
    
    // Character selection
    int selectedCharacter; // 0 = Cuphead, 1 = Mugman
    
    // Frame rate
    const int FPS = 60;
    
public:
    Game();
    ~Game();
    
    // Core game loop methods
    void run();
    void processEvents();
    void update(float dt);
    void render();
    
    // State management
    void changeState(GameState newState);
    GameState getState() const { return currentState; }
    
    // Game controls
    void pauseGame();
    void resumeGame();
    void restartLevel();
    void saveGame();
    void loadGame();
    void rewind(); // 10-second rewind feature
    
    // Character management
    void selectCharacter(int characterId);
    void switchCharacter(); // Switch between Cuphead and Mugman during gameplay
    
    // Level management
    void loadLevel(int levelId);
    void startBossFight();
    
    // Accessors
    sf::RenderWindow& getWindow() { return window; }
    Player* getPlayer() { return player.get(); }
    float getDeltaTime() const { return deltaTime; }
    
    // Utility
    bool isGameRunning() const { return isRunning; }
};

#endif // GAME_H
