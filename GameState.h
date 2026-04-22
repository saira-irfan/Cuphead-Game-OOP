/*
 * Cuphead Clone - OOP Final Project
 * GameState.h - Save/Load system and 10-second rewind feature
 * 
 * Demonstrates use of data structures for game state management
 */

#ifndef GAMESTATE_H
#define GAMESTATE_H

#include <SFML/Graphics.hpp>
#include <vector>
#include <deque>
#include <string>
#include <fstream>
#include <memory>

// Forward declarations
class Player;
class Enemy;
class Level;

/*
 * Snapshot - Captures complete game state at a moment in time
 * Used for both save/load and rewind functionality
 */
struct GameSnapshot {
    // Timestamp
    float gameTime;
    
    // Player state
    float playerX, playerY;
    float playerVelX, playerVelY;
    int playerHealth;
    int playerLives;
    int superMeter;
    int currentWeaponSlot;
    bool facingRight;
    int playerState;
    
    // Level state
    int currentLevelId;
    float cameraX, cameraY;
    float levelTime;
    
    // Score
    int currentScore;
    
    // Enemy states (simplified - just positions and health)
    struct EnemyState {
        int enemyType;
        float x, y;
        int health;
        bool isActive;
    };
    std::vector<EnemyState> enemyStates;
    
    // Serialization
    void serialize(std::ofstream& file) const;
    void deserialize(std::ifstream& file);
};

/*
 * RewindBuffer - Circular buffer for storing recent game states
 * Stores last 10 seconds of gameplay at 60 FPS = 600 frames
 */
class RewindBuffer {
private:
    std::deque<GameSnapshot> buffer;
    const size_t maxSize;       // Max frames to store
    const float frameInterval;  // Time between stored frames
    float timeSinceLastStore;
    
public:
    RewindBuffer(float duration = 10.0f, int fps = 60);
    ~RewindBuffer();
    
    // Store current state
    void storeFrame(const GameSnapshot& snapshot);
    
    // Get state from N seconds ago
    GameSnapshot getStateSecondsAgo(float seconds) const;
    
    // Get oldest available state
    GameSnapshot getOldestState() const;
    
    // Clear buffer
    void clear();
    
    // Check if rewind is available
    bool canRewind() const { return !buffer.empty(); }
    float getAvailableRewindTime() const;
    
    // Update timer
    void update(float deltaTime);
    bool shouldStoreFrame() const;
    void resetStoreTimer();
};

/*
 * SaveManager - Handles saving and loading game progress
 */
class SaveManager {
private:
    std::string saveDirectory;
    std::string saveFileName;
    
    // Auto-save settings
    bool autoSaveEnabled;
    float autoSaveInterval;
    float timeSinceAutoSave;
    
public:
    SaveManager();
    ~SaveManager();
    
    // Save game to file
    bool saveGame(const GameSnapshot& snapshot, const std::string& filename = "");
    
    // Load game from file
    bool loadGame(GameSnapshot& snapshot, const std::string& filename = "");
    
    // Check if save exists
    bool saveExists(const std::string& filename = "") const;
    
    // Delete save file
    bool deleteSave(const std::string& filename = "");
    
    // Auto-save functionality
    void enableAutoSave(bool enable) { autoSaveEnabled = enable; }
    void setAutoSaveInterval(float seconds) { autoSaveInterval = seconds; }
    void updateAutoSave(float deltaTime, const GameSnapshot& currentState);
    
    // Get save file path
    std::string getSaveFilePath(const std::string& filename = "") const;
};

/*
 * GameStateManager - Main class managing game state, saves, and rewind
 * Demonstrates Composition: Contains SaveManager and RewindBuffer
 */
class GameStateManager {
private:
    std::unique_ptr<SaveManager> saveManager;
    std::unique_ptr<RewindBuffer> rewindBuffer;
    
    // Reference to game objects for capturing state
    Player* player;
    Level* currentLevel;
    int* currentScore;
    
    // Pause state
    bool isPaused;
    bool isRewinding;
    float rewindSpeed;
    
    // Current snapshot for quick access
    GameSnapshot currentSnapshot;
    
public:
    GameStateManager();
    ~GameStateManager();
    
    // Set references
    void setPlayer(Player* p) { player = p; }
    void setLevel(Level* l) { currentLevel = l; }
    void setScoreRef(int* score) { currentScore = score; }
    
    // Update - called every frame
    void update(float deltaTime);
    
    // Capture current game state
    GameSnapshot captureCurrentState();
    
    // Apply a snapshot to restore game state
    void applySnapshot(const GameSnapshot& snapshot);
    
    // Save/Load
    bool saveGame(const std::string& filename = "");
    bool loadGame(const std::string& filename = "");
    bool hasSaveFile(const std::string& filename = "") const;
    
    // Rewind functionality
    void startRewind();
    void stopRewind();
    void rewindToSeconds(float seconds);
    bool isRewindAvailable() const { return rewindBuffer && rewindBuffer->canRewind(); }
    float getAvailableRewindTime() const;
    
    // Pause
    void pause();
    void resume();
    bool getIsPaused() const { return isPaused; }
    
    // Auto-save
    void enableAutoSave(bool enable);
};

#endif // GAMESTATE_H
