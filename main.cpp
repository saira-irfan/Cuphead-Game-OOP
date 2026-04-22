/*
 * Cuphead Clone - OOP Final Project
 * main.cpp - Entry Point (SFML 3 Compatible)
 * 
 * OOP Principles Demonstrated:
 * - The game is encapsulated in the Game class
 * - All subsystems are managed through composition
 * - Polymorphism allows for different character and enemy types
 */

#include <iostream>
#include <memory>
#include <cmath>
#include <vector>
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>

#include "Player.h"
#include "Weapon.h"
#include "Level.h"
#include "ScoreManager.h"
#include "SoundManager.h"
#include "PlaceholderAssets.h"

// Screen constants (local to this file)
static const unsigned int MAIN_SCREEN_WIDTH = 1136;
static const unsigned int MAIN_SCREEN_HEIGHT = 896;
static const unsigned int MAIN_TARGET_FPS = 60;

// Simple demo mode for testing
void runDemoMode(sf::RenderWindow& window);

int main() {
    std::cout << "==================================" << std::endl;
    std::cout << "  Cuphead Clone - OOP Final Project" << std::endl;
    std::cout << "==================================" << std::endl;
    std::cout << std::endl;
    
    // Initialize placeholder assets for testing without real assets
    PlaceholderAssets::initialize();
    std::cout << "Placeholder assets initialized." << std::endl;
    
    // Create window (SFML 3 syntax)
    sf::RenderWindow window(sf::VideoMode({MAIN_SCREEN_WIDTH, MAIN_SCREEN_HEIGHT}), 
                           "Cuphead Clone - OOP Final Project");
    window.setVerticalSyncEnabled(true);
    window.setFramerateLimit(MAIN_TARGET_FPS);
    
    std::cout << "Window created: " << MAIN_SCREEN_WIDTH << "x" << MAIN_SCREEN_HEIGHT << std::endl;
    std::cout << "Target FPS: " << MAIN_TARGET_FPS << std::endl;
    std::cout << std::endl;
    
    // Initialize sound manager
    SoundManager& soundManager = SoundManager::getInstance();
    soundManager.loadAllSounds();
    std::cout << "Sound manager initialized." << std::endl;
    
    // Initialize score manager
    ScoreManager& scoreManager = ScoreManager::getInstance();
    std::cout << "Score manager initialized." << std::endl;
    
    std::cout << std::endl;
    std::cout << "Controls:" << std::endl;
    std::cout << "  WASD/Arrow Keys - Move" << std::endl;
    std::cout << "  Space - Jump" << std::endl;
    std::cout << "  Left Shift - Dash" << std::endl;
    std::cout << "  Z - Shoot" << std::endl;
    std::cout << "  X - Parry" << std::endl;
    std::cout << "  C - EX Move" << std::endl;
    std::cout << "  V - Super Attack" << std::endl;
    std::cout << "  Tab - Switch Weapon" << std::endl;
    std::cout << "  Escape - Pause/Menu" << std::endl;
    std::cout << "  1 - Select Cuphead" << std::endl;
    std::cout << "  2 - Select Mugman" << std::endl;
    std::cout << std::endl;
    
    // Run demo mode
    runDemoMode(window);
    
    return 0;
}

// Simplified demo mode for testing
void runDemoMode(sf::RenderWindow& window) {
    enum class DemoState {
        MAIN_MENU,
        CHARACTER_SELECT,
        OVERWORLD,
        SHOP,
        PLAYING,
        PAUSED,
        GAME_OVER,
        LEVEL_COMPLETE
    };
    DemoState state = DemoState::MAIN_MENU;
    
    // Shop system
    int shopSelection = 0;
    int coins = 100;  // Starting coins
    struct ShopItem {
        std::string name;
        std::string description;
        int price;
        bool purchased;
    };
    std::vector<ShopItem> shopItems = {
        {"Extra HP", "+1 Max Health", 30, false},
        {"Spread Shot", "Wide shot pattern", 40, false},
        {"Smoke Bomb", "Invincible dash", 35, false},
        {"Super Meter+", "Faster super charge", 50, false},
        {"Twin Heart", "+2 Max Health", 60, false}
    };
    
    // Menu selection
    int menuSelection = 0;  // 0 = Play, 1 = Controls, 2 = Quit
    bool showControls = false;
    
    // Player selection
    std::unique_ptr<Player> player;
    std::string currentCharacter = "Cuphead";  // Track which character is active
    int selectedChar = 0;  // 0 = Cuphead, 1 = Mugman
    
    // Overworld system
    struct LevelNode {
        float x, y;
        std::string name;
        std::string type;  // "level" or "boss" or "shop"
        bool unlocked;
        bool completed;
    };
    std::vector<LevelNode> levelNodes = {
        {200.f, 500.f, "Forest Follies", "level", true, false},
        {450.f, 350.f, "Treetop Trouble", "level", true, false},
        {700.f, 500.f, "Boss: Goopy", "boss", true, false},
        {900.f, 300.f, "Shop", "shop", true, false}
    };
    int currentNode = 0;
    float overworldPlayerX = 200.f;
    float overworldPlayerY = 500.f;
    float overworldSpeed = 200.f;
    
    // Overworld textures
    sf::Texture overworldBgTexture, overworldMapTexture, levelIconTexture, bossIconTexture, shopIconTexture;
    bool hasOverworldBg = overworldBgTexture.loadFromFile("Data/overworld_bg.png");
    bool hasOverworldMap = overworldMapTexture.loadFromFile("Data/overworld_map.png");
    bool hasLevelIcon = levelIconTexture.loadFromFile("Data/level_icon.png");
    bool hasBossIcon = bossIconTexture.loadFromFile("Data/boss_icon.png");
    bool hasShopIcon = shopIconTexture.loadFromFile("Data/shop_icon.png");
    
    // Overworld music
    sf::Music overworldMusic;
    bool hasOverworldMusic = overworldMusic.openFromFile("Data/Audio/overworld_music.ogg");
    if (hasOverworldMusic) {
        overworldMusic.setLooping(true);
        overworldMusic.setVolume(50.f);
    }
    
    // Level
    std::unique_ptr<Level> level;
    
    // Timing
    sf::Clock clock;
    float deltaTime = 0.0f;
    
    // Ground level
    const float GROUND_Y = static_cast<float>(MAIN_SCREEN_HEIGHT) - 150.0f;
    
    // Camera system for scrolling
    sf::View gameView(sf::FloatRect({0.f, 0.f}, {static_cast<float>(MAIN_SCREEN_WIDTH), static_cast<float>(MAIN_SCREEN_HEIGHT)}));
    sf::View uiView(sf::FloatRect({0.f, 0.f}, {static_cast<float>(MAIN_SCREEN_WIDTH), static_cast<float>(MAIN_SCREEN_HEIGHT)}));  // Fixed UI view
    float cameraX = 0.f;
    const float LEVEL_WIDTH = 5000.f;  // Level is 5000 units wide
    
    // Load character textures
    sf::Texture cupheadTexture, mugmanTexture, backgroundTexture, groundTexture;
    if (!cupheadTexture.loadFromFile("Data/Cuphead.png")) {
        std::cout << "Failed to load Cuphead.png" << std::endl;
    }
    if (!mugmanTexture.loadFromFile("Data/Mugman.png")) {
        std::cout << "Failed to load Mugman.png" << std::endl;
    }
    if (!backgroundTexture.loadFromFile("Data/background_sky.png")) {
        std::cout << "Failed to load background_sky.png" << std::endl;
    }
    if (!groundTexture.loadFromFile("Data/ground.png")) {
        std::cout << "Failed to load ground.png" << std::endl;
    }
    
    // Create sprites
    sf::Sprite cupheadSprite(cupheadTexture);
    sf::Sprite mugmanSprite(mugmanTexture);
    std::optional<sf::Sprite> bgSprite;
    if (backgroundTexture.getSize().x > 0) {
        bgSprite.emplace(backgroundTexture);
        // Scale background to fill screen
        float scaleX = static_cast<float>(MAIN_SCREEN_WIDTH) / backgroundTexture.getSize().x;
        float scaleY = static_cast<float>(MAIN_SCREEN_HEIGHT) / backgroundTexture.getSize().y;
        bgSprite->setScale({scaleX, scaleY});
    }
    
    // Create ground sprite
    std::optional<sf::Sprite> groundSprite;
    if (groundTexture.getSize().x > 0) {
        groundSprite.emplace(groundTexture);
        // Scale ground to fill width and position at bottom
        float groundScaleX = static_cast<float>(MAIN_SCREEN_WIDTH) / groundTexture.getSize().x;
        groundSprite->setScale({groundScaleX, 1.5f});
        groundSprite->setPosition({0.f, GROUND_Y});
    }
    
    // Load font
    sf::Font font;
    if (!font.openFromFile("Data/arial.ttf")) {
        std::cout << "Failed to load font" << std::endl;
    }
    
    // Score manager reference
    ScoreManager& scoreManager = ScoreManager::getInstance();
    
    // Main game loop
    while (window.isOpen()) {
        deltaTime = clock.restart().asSeconds();
        if (deltaTime > 0.1f) deltaTime = 0.1f;
        
        // Event handling (SFML 3 syntax)
        while (const auto event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
            }
            
            if (const auto* keyEvent = event->getIf<sf::Event::KeyPressed>()) {
                // Main Menu input handling
                if (state == DemoState::MAIN_MENU) {
                    if (showControls) {
                        // In controls view - go back
                        if (keyEvent->code == sf::Keyboard::Key::Escape || 
                            keyEvent->code == sf::Keyboard::Key::Enter) {
                            showControls = false;
                        }
                    } else {
                        // Menu navigation
                        if (keyEvent->code == sf::Keyboard::Key::Up || keyEvent->code == sf::Keyboard::Key::W) {
                            menuSelection = (menuSelection - 1 + 3) % 3;
                        }
                        else if (keyEvent->code == sf::Keyboard::Key::Down || keyEvent->code == sf::Keyboard::Key::S) {
                            menuSelection = (menuSelection + 1) % 3;
                        }
                        else if (keyEvent->code == sf::Keyboard::Key::Enter || keyEvent->code == sf::Keyboard::Key::Space) {
                            if (menuSelection == 0) {
                                // Play Game
                                state = DemoState::CHARACTER_SELECT;
                            } else if (menuSelection == 1) {
                                // Controls
                                showControls = true;
                            } else if (menuSelection == 2) {
                                // Quit
                                window.close();
                            }
                        }
                        else if (keyEvent->code == sf::Keyboard::Key::Escape) {
                            window.close();
                        }
                    }
                }
                else if (state == DemoState::CHARACTER_SELECT) {
                    // Go back to main menu
                    if (keyEvent->code == sf::Keyboard::Key::Escape) {
                        state = DemoState::MAIN_MENU;
                    }
                    // Left/Right to switch selection
                    else if (keyEvent->code == sf::Keyboard::Key::Left || keyEvent->code == sf::Keyboard::Key::A) {
                        selectedChar = 0;
                    }
                    else if (keyEvent->code == sf::Keyboard::Key::Right || keyEvent->code == sf::Keyboard::Key::D) {
                        selectedChar = 1;
                    }
                    // Enter or Space to confirm - go to overworld
                    else if (keyEvent->code == sf::Keyboard::Key::Enter || 
                             keyEvent->code == sf::Keyboard::Key::Space ||
                             keyEvent->code == sf::Keyboard::Key::Num1 ||
                             keyEvent->code == sf::Keyboard::Key::Num2) {
                        // Override with direct number key if pressed
                        if (keyEvent->code == sf::Keyboard::Key::Num1) selectedChar = 0;
                        if (keyEvent->code == sf::Keyboard::Key::Num2) selectedChar = 1;
                        
                        if (selectedChar == 0) {
                            currentCharacter = "Cuphead";
                            std::cout << "Selected: Cuphead (Double Damage Super)" << std::endl;
                        } else {
                            currentCharacter = "Mugman";
                            std::cout << "Selected: Mugman (Invincibility Super)" << std::endl;
                        }
                        
                        // Go to overworld instead of directly to level
                        overworldPlayerX = levelNodes[0].x;
                        overworldPlayerY = levelNodes[0].y;
                        currentNode = 0;
                        state = DemoState::OVERWORLD;
                        
                        // Start overworld music
                        if (hasOverworldMusic) {
                            overworldMusic.play();
                        }
                    }
                    // Press 3 to go directly to Boss Fight
                    else if (keyEvent->code == sf::Keyboard::Key::Num3) {
                        if (selectedChar == 0) {
                            currentCharacter = "Cuphead";
                            player = std::make_unique<Cuphead>();
                        } else {
                            currentCharacter = "Mugman";
                            player = std::make_unique<Mugman>();
                        }
                        player->setupAnimations();
                        player->setPosition(100.0f, GROUND_Y - 100.0f);
                        
                        level = std::make_unique<BossLevel>();
                        level->setPlayer(player.get());
                        level->setScoreManager(&scoreManager);
                        level->load();
                        
                        cameraX = 0.f;
                        state = DemoState::PLAYING;
                        std::cout << "Direct Boss Fight! Selected: " << currentCharacter << std::endl;
                    }
                    else if (keyEvent->code == sf::Keyboard::Key::Escape) {
                        state = DemoState::MAIN_MENU;
                    }
                }
                else if (state == DemoState::OVERWORLD) {
                    // Enter to select level
                    if (keyEvent->code == sf::Keyboard::Key::Enter || 
                        keyEvent->code == sf::Keyboard::Key::Space) {
                        // Stop overworld music when entering level
                        if (hasOverworldMusic) {
                            overworldMusic.stop();
                        }
                        
                        // Launch the level based on current node
                        if (levelNodes[currentNode].type == "level") {
                            if (selectedChar == 0) {
                                player = std::make_unique<Cuphead>();
                            } else {
                                player = std::make_unique<Mugman>();
                            }
                            player->setupAnimations();
                            player->setPosition(100.0f, GROUND_Y - 100.0f);
                            
                            level = std::make_unique<ForestFollies>();
                            level->setPlayer(player.get());
                            level->setScoreManager(&scoreManager);
                            level->load();
                            
                            cameraX = 0.f;
                            state = DemoState::PLAYING;
                            std::cout << "Entering: " << levelNodes[currentNode].name << std::endl;
                        }
                        else if (levelNodes[currentNode].type == "boss") {
                            if (selectedChar == 0) {
                                player = std::make_unique<Cuphead>();
                            } else {
                                player = std::make_unique<Mugman>();
                            }
                            player->setupAnimations();
                            player->setPosition(100.0f, GROUND_Y - 100.0f);
                            
                            level = std::make_unique<BossLevel>();
                            level->setPlayer(player.get());
                            level->setScoreManager(&scoreManager);
                            level->load();
                            
                            cameraX = 0.f;
                            state = DemoState::PLAYING;
                            std::cout << "Entering Boss Fight!" << std::endl;
                        }
                        else if (levelNodes[currentNode].type == "shop") {
                            state = DemoState::SHOP;
                            shopSelection = 0;
                        }
                    }
                    else if (keyEvent->code == sf::Keyboard::Key::Escape) {
                        state = DemoState::CHARACTER_SELECT;
                    }
                }
                else if (state == DemoState::SHOP) {
                    if (keyEvent->code == sf::Keyboard::Key::Up) {
                        shopSelection = (shopSelection - 1 + static_cast<int>(shopItems.size())) % static_cast<int>(shopItems.size());
                    }
                    else if (keyEvent->code == sf::Keyboard::Key::Down) {
                        shopSelection = (shopSelection + 1) % static_cast<int>(shopItems.size());
                    }
                    else if (keyEvent->code == sf::Keyboard::Key::Enter) {
                        if (!shopItems[shopSelection].purchased && coins >= shopItems[shopSelection].price) {
                            coins -= shopItems[shopSelection].price;
                            shopItems[shopSelection].purchased = true;
                            std::cout << "Purchased: " << shopItems[shopSelection].name << std::endl;
                        }
                    }
                    else if (keyEvent->code == sf::Keyboard::Key::Escape) {
                        state = DemoState::OVERWORLD;
                    }
                }
                else if (state == DemoState::PLAYING) {
                    if (keyEvent->code == sf::Keyboard::Key::Escape) {
                        state = DemoState::PAUSED;
                    }
                    else if (keyEvent->code == sf::Keyboard::Key::Space) {
                        if (player) player->jump();
                    }
                }
                else if (state == DemoState::PAUSED) {
                    if (keyEvent->code == sf::Keyboard::Key::Escape) {
                        state = DemoState::PLAYING;
                    }
                    else if (keyEvent->code == sf::Keyboard::Key::R) {
                        state = DemoState::MAIN_MENU;
                        player.reset();
                        level.reset();
                        scoreManager.resetScore();
                    }
                }
            }
        }
        
        // Update Overworld
        if (state == DemoState::OVERWORLD) {
            // Move player on overworld with arrow keys
            float moveX = 0.f, moveY = 0.f;
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left) || 
                sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A)) {
                moveX = -1.f;
            }
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right) || 
                sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D)) {
                moveX = 1.f;
            }
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up) || 
                sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W)) {
                moveY = -1.f;
            }
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down) || 
                sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S)) {
                moveY = 1.f;
            }
            
            overworldPlayerX += moveX * overworldSpeed * deltaTime;
            overworldPlayerY += moveY * overworldSpeed * deltaTime;
            
            // Keep in bounds
            if (overworldPlayerX < 50) overworldPlayerX = 50;
            if (overworldPlayerX > MAIN_SCREEN_WIDTH - 50) overworldPlayerX = MAIN_SCREEN_WIDTH - 50;
            if (overworldPlayerY < 100) overworldPlayerY = 100;
            if (overworldPlayerY > MAIN_SCREEN_HEIGHT - 100) overworldPlayerY = MAIN_SCREEN_HEIGHT - 100;
            
            // Check proximity to level nodes
            for (size_t i = 0; i < levelNodes.size(); i++) {
                float dx = overworldPlayerX - levelNodes[i].x;
                float dy = overworldPlayerY - levelNodes[i].y;
                float dist = std::sqrt(dx*dx + dy*dy);
                if (dist < 60.f) {
                    currentNode = static_cast<int>(i);
                }
            }
        }
        
        // Update
        if (state == DemoState::PLAYING && player) {
            // Handle movement input
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left) || 
                sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A)) {
                player->moveLeft();
            }
            else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right) || 
                     sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D)) {
                player->moveRight();
            }
            else {
                player->stopMoving();
            }
            
            // Jump (W or Up or Space) - using static to prevent continuous jumping
            static bool jumpKeyWasPressed = false;
            bool jumpKeyPressed = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W) ||
                                  sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up) ||
                                  sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space);
            if (jumpKeyPressed && !jumpKeyWasPressed) {
                player->jump();
            }
            jumpKeyWasPressed = jumpKeyPressed;
            
            // Dash
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LShift)) {
                player->dash();
            }
            
            // Shoot (hold for Charge weapon)
            static bool shootKeyPressed = false;
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Z)) {
                player->shoot();
                shootKeyPressed = true;
            } else {
                if (shootKeyPressed) {
                    player->stopShooting();  // Release charge shot
                    shootKeyPressed = false;
                }
            }
            
            // Parry
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::X)) {
                player->parry();
            }
            
            // EX Move
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::C)) {
                player->executeEXMove();
            }
            
            // Super Art (V key) - only trigger once per press
            static bool vKeyPressed = false;
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::V)) {
                if (!vKeyPressed) {
                    if (player->hasFullMeter()) {
                        player->activateSuperArt();
                        std::cout << "Super Art Activated! Cards: " << player->getCards() << std::endl;
                    } else {
                        std::cout << "Need 5 cards for Super Art. Current: " << player->getCards() << std::endl;
                    }
                    vKeyPressed = true;
                }
            } else {
                vKeyPressed = false;
            }
            
            // Switch weapon (TAB)
            static bool tabPressed = false;
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Tab)) {
                if (!tabPressed) {
                    player->switchWeapon();
                    tabPressed = true;
                }
            } else {
                tabPressed = false;
            }
            
            // Weapon selection with number keys (1-6)
            static bool numKeysPressed[6] = {false, false, false, false, false, false};
            sf::Keyboard::Key numKeys[6] = {
                sf::Keyboard::Key::Num1, sf::Keyboard::Key::Num2, sf::Keyboard::Key::Num3,
                sf::Keyboard::Key::Num4, sf::Keyboard::Key::Num5, sf::Keyboard::Key::Num6
            };
            for (int i = 0; i < 6; i++) {
                if (sf::Keyboard::isKeyPressed(numKeys[i])) {
                    if (!numKeysPressed[i]) {
                        player->selectWeapon(i + 1);
                        numKeysPressed[i] = true;
                    }
                } else {
                    numKeysPressed[i] = false;
                }
            }
            
            // Switch character during gameplay (Q key)
            static bool switchCharPressed = false;
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Q)) {
                if (!switchCharPressed) {
                    // Save current player state
                    sf::Vector2f currentPos = player->getPosition();
                    int currentHealth = player->getHealth();
                    int currentCards = player->getCards();
                    
                    // Switch character
                    selectedChar = (selectedChar == 0) ? 1 : 0;
                    
                    if (selectedChar == 0) {
                        player = std::make_unique<Cuphead>();
                        currentCharacter = "Cuphead";
                        std::cout << "Switched to Cuphead!" << std::endl;
                    } else {
                        player = std::make_unique<Mugman>();
                        currentCharacter = "Mugman";
                        std::cout << "Switched to Mugman!" << std::endl;
                    }
                    
                    // Restore state to new character
                    player->setupAnimations();
                    player->setPosition(currentPos.x, currentPos.y);
                    
                    // Transfer health and cards
                    while (player->getHealth() > currentHealth) {
                        player->takeDamage(1);
                    }
                    for (int i = 0; i < currentCards; i++) {
                        player->addCard(1);
                    }
                    
                    // Update level with new player reference
                    if (level) {
                        level->setPlayer(player.get());
                    }
                    
                    switchCharPressed = true;
                }
            } else {
                switchCharPressed = false;
            }
            
            // Update player
            player->update(deltaTime);
            
            // Apply ground collision
            if (player->getPosition().y > GROUND_Y - 64.0f) {
                player->setPosition(player->getPosition().x, GROUND_Y - 64.0f);
                // Player handles ground state internally
            }
            
            // First, clamp player to level bounds
            sf::Vector2f pos = player->getPosition();
            if (pos.x < 0) player->setPosition(0, pos.y);
            if (pos.x > LEVEL_WIDTH - 64) player->setPosition(LEVEL_WIDTH - 64, pos.y);
            
            // Update camera to follow player - player stays centered
            cameraX = player->getPosition().x - MAIN_SCREEN_WIDTH / 2.0f + 32.0f;
            // Clamp camera to level bounds
            if (cameraX < 0) cameraX = 0;
            if (cameraX > LEVEL_WIDTH - MAIN_SCREEN_WIDTH) cameraX = LEVEL_WIDTH - MAIN_SCREEN_WIDTH;
            gameView.setCenter({cameraX + MAIN_SCREEN_WIDTH / 2.0f, static_cast<float>(MAIN_SCREEN_HEIGHT) / 2.0f});
            
            // Update level with current camera position
            if (level) {
                level->setCameraX(cameraX);
                level->update(deltaTime);
                
                // Check for level complete
                if (level->isLevelCompleted()) {
                    state = DemoState::LEVEL_COMPLETE;
                }
                // Check for game over (level failed or player dead)
                if (level->isLevelFailed() || player->isDead()) {
                    state = DemoState::GAME_OVER;
                }
            }
            
            // Update score manager
            scoreManager.updateLevelTime(deltaTime);
        }
        
        // Render
        window.clear(sf::Color(135, 206, 235)); // Sky blue
        
        if (state == DemoState::MAIN_MENU) {
            // Draw dark background
            sf::RectangleShape bg({static_cast<float>(MAIN_SCREEN_WIDTH), static_cast<float>(MAIN_SCREEN_HEIGHT)});
            bg.setFillColor(sf::Color(20, 20, 40));
            window.draw(bg);
            
            // Game Title
            sf::Text title(font, "CUPHEAD CLONE", 72);
            title.setFillColor(sf::Color::Yellow);
            title.setOutlineColor(sf::Color::Red);
            title.setOutlineThickness(4.f);
            title.setPosition({320.f, 80.f});
            window.draw(title);
            
            sf::Text subtitle(font, "OOP Final Project - Fall 2025", 24);
            subtitle.setFillColor(sf::Color(200, 200, 200));
            subtitle.setPosition({400.f, 170.f});
            window.draw(subtitle);
            
            // Draw characters on sides - smaller and positioned inside screen
            cupheadSprite.setScale({2.0f, 2.0f});
            cupheadSprite.setPosition({80.f, 320.f});
            window.draw(cupheadSprite);
            
            mugmanSprite.setScale({2.0f, 2.0f});
            mugmanSprite.setPosition({920.f, 320.f});
            window.draw(mugmanSprite);
            
            if (!showControls) {
                // Menu Options
                std::string menuOptions[] = {"PLAY GAME", "CONTROLS", "QUIT"};
                for (int i = 0; i < 3; i++) {
                    sf::RectangleShape menuBox({300.f, 60.f});
                    menuBox.setPosition({418.f, 280.f + i * 80.f});
                    menuBox.setFillColor(menuSelection == i ? sf::Color(80, 80, 120) : sf::Color(40, 40, 60));
                    menuBox.setOutlineColor(menuSelection == i ? sf::Color::Yellow : sf::Color::White);
                    menuBox.setOutlineThickness(menuSelection == i ? 4.f : 2.f);
                    window.draw(menuBox);
                    
                    sf::Text menuText(font, menuOptions[i], 32);
                    menuText.setFillColor(menuSelection == i ? sf::Color::Yellow : sf::Color::White);
                    menuText.setPosition({480.f, 290.f + i * 80.f});
                    window.draw(menuText);
                }
                
                // Navigation hint
                sf::Text navHint(font, "UP/DOWN to select, ENTER to confirm", 20);
                navHint.setFillColor(sf::Color(150, 150, 150));
                navHint.setPosition({400.f, 550.f});
                window.draw(navHint);
            } else {
                // Controls Panel
                sf::RectangleShape controlsPanel({700.f, 500.f});
                controlsPanel.setPosition({218.f, 220.f});
                controlsPanel.setFillColor(sf::Color(30, 30, 50, 240));
                controlsPanel.setOutlineColor(sf::Color::Yellow);
                controlsPanel.setOutlineThickness(3.f);
                window.draw(controlsPanel);
                
                sf::Text controlsTitle(font, "CONTROLS", 42);
                controlsTitle.setFillColor(sf::Color::Yellow);
                controlsTitle.setPosition({470.f, 235.f});
                window.draw(controlsTitle);
                
                // Controls list
                std::vector<std::pair<std::string, std::string>> controls = {
                    {"MOVEMENT", "Arrow Keys / WASD"},
                    {"JUMP", "Space / W / Up Arrow"},
                    {"SHOOT", "Z (Hold for Charge weapon)"},
                    {"DASH", "Left Shift"},
                    {"PARRY", "X (Mid-air on pink objects)"},
                    {"EX MOVE", "C (Uses 1 card)"},
                    {"SUPER ART", "V (Uses all 5 cards)"},
                    {"SWITCH WEAPON", "TAB"},
                    {"SELECT WEAPON", "1-6 Keys"},
                    {"PAUSE", "ESC"}
                };
                
                float yPos = 295.f;
                for (const auto& ctrl : controls) {
                    sf::Text keyText(font, ctrl.first + ":", 18);
                    keyText.setFillColor(sf::Color::Yellow);
                    keyText.setPosition({250.f, yPos});
                    window.draw(keyText);
                    
                    sf::Text actionText(font, ctrl.second, 18);
                    actionText.setFillColor(sf::Color::White);
                    actionText.setPosition({480.f, yPos});
                    window.draw(actionText);
                    
                    yPos += 28.f;
                }
                
                // Weapons section
                sf::Text weaponsTitle(font, "WEAPONS:", 20);
                weaponsTitle.setFillColor(sf::Color::Cyan);
                weaponsTitle.setPosition({250.f, yPos + 10.f});
                window.draw(weaponsTitle);
                
                std::string weapons = "1:Peashooter  2:Spread  3:Chaser  4:Lobber  5:Charge  6:Roundabout";
                sf::Text weaponsText(font, weapons, 16);
                weaponsText.setFillColor(sf::Color::White);
                weaponsText.setPosition({250.f, yPos + 35.f});
                window.draw(weaponsText);
                
                sf::Text backHint(font, "Press ESC or ENTER to go back", 20);
                backHint.setFillColor(sf::Color(150, 150, 150));
                backHint.setPosition({420.f, 680.f});
                window.draw(backHint);
            }
            
            // Credits
            sf::Text credits(font, "CS-1004: Object Oriented Programming", 18);
            credits.setFillColor(sf::Color(100, 100, 100));
            credits.setPosition({420.f, 830.f});
            window.draw(credits);
        }
        else if (state == DemoState::CHARACTER_SELECT) {
            // Draw background
            sf::RectangleShape bg({static_cast<float>(MAIN_SCREEN_WIDTH), static_cast<float>(MAIN_SCREEN_HEIGHT)});
            bg.setFillColor(sf::Color(30, 30, 60));
            window.draw(bg);
            
            // Title text
            sf::Text title(font, "SELECT YOUR CHARACTER", 48);
            title.setFillColor(sf::Color::Yellow);
            title.setOutlineColor(sf::Color(150, 100, 0));
            title.setOutlineThickness(2.f);
            title.setPosition({280.f, 40.f});
            window.draw(title);
            
            // Character panel positions - properly centered and spaced
            float leftPanelX = 180.f;
            float rightPanelX = 620.f;
            float panelY = 140.f;
            float panelWidth = 280.f;
            float panelHeight = 420.f;
            
            // Selection box around Cuphead (draw first as background)
            sf::RectangleShape cupheadBox({panelWidth, panelHeight});
            cupheadBox.setPosition({leftPanelX, panelY});
            cupheadBox.setFillColor(selectedChar == 0 ? sf::Color(60, 40, 40, 150) : sf::Color(40, 40, 60, 100));
            cupheadBox.setOutlineColor(selectedChar == 0 ? sf::Color::Yellow : sf::Color(100, 100, 100));
            cupheadBox.setOutlineThickness(selectedChar == 0 ? 5.f : 2.f);
            window.draw(cupheadBox);
            
            // Selection box around Mugman
            sf::RectangleShape mugmanBox({panelWidth, panelHeight});
            mugmanBox.setPosition({rightPanelX, panelY});
            mugmanBox.setFillColor(selectedChar == 1 ? sf::Color(40, 40, 60, 150) : sf::Color(40, 40, 60, 100));
            mugmanBox.setOutlineColor(selectedChar == 1 ? sf::Color::Yellow : sf::Color(100, 100, 100));
            mugmanBox.setOutlineThickness(selectedChar == 1 ? 5.f : 2.f);
            window.draw(mugmanBox);
            
            // Scale and position Cuphead sprite - centered inside panel
            cupheadSprite.setScale({2.2f, 2.2f});
            float cupheadSpriteWidth = cupheadTexture.getSize().x * 2.2f;
            cupheadSprite.setPosition({leftPanelX + (panelWidth - cupheadSpriteWidth) / 2.f, panelY + 40.f});
            window.draw(cupheadSprite);
            
            // Scale and position Mugman sprite - centered inside panel
            mugmanSprite.setScale({2.2f, 2.2f});
            float mugmanSpriteWidth = mugmanTexture.getSize().x * 2.2f;
            mugmanSprite.setPosition({rightPanelX + (panelWidth - mugmanSpriteWidth) / 2.f, panelY + 40.f});
            window.draw(mugmanSprite);
            
            // Character labels - centered below sprites
            sf::Text cupheadLabel(font, "CUPHEAD", 32);
            cupheadLabel.setFillColor(sf::Color::White);
            cupheadLabel.setOutlineColor(sf::Color::Black);
            cupheadLabel.setOutlineThickness(1.f);
            cupheadLabel.setPosition({leftPanelX + 60.f, panelY + panelHeight - 110.f});
            window.draw(cupheadLabel);
            
            sf::Text mugmanLabel(font, "MUGMAN", 32);
            mugmanLabel.setFillColor(sf::Color::White);
            mugmanLabel.setOutlineColor(sf::Color::Black);
            mugmanLabel.setOutlineThickness(1.f);
            mugmanLabel.setPosition({rightPanelX + 65.f, panelY + panelHeight - 110.f});
            window.draw(mugmanLabel);
            
            // Character abilities - inside panels
            sf::Text cupheadAbility(font, "SUPER ART:", 16);
            cupheadAbility.setFillColor(sf::Color(200, 200, 200));
            cupheadAbility.setPosition({leftPanelX + 80.f, panelY + panelHeight - 70.f});
            window.draw(cupheadAbility);
            
            sf::Text cupheadAbility2(font, "Double Damage (10s)", 18);
            cupheadAbility2.setFillColor(sf::Color::Red);
            cupheadAbility2.setPosition({leftPanelX + 45.f, panelY + panelHeight - 45.f});
            window.draw(cupheadAbility2);
            
            sf::Text mugmanAbility(font, "SUPER ART:", 16);
            mugmanAbility.setFillColor(sf::Color(200, 200, 200));
            mugmanAbility.setPosition({rightPanelX + 80.f, panelY + panelHeight - 70.f});
            window.draw(mugmanAbility);
            
            sf::Text mugmanAbility2(font, "Invincibility (5s)", 18);
            mugmanAbility2.setFillColor(sf::Color::Cyan);
            mugmanAbility2.setPosition({rightPanelX + 55.f, panelY + panelHeight - 45.f});
            window.draw(mugmanAbility2);
            
            // VS text in middle
            sf::Text vsText(font, "VS", 40);
            vsText.setFillColor(sf::Color(150, 150, 150));
            vsText.setPosition({leftPanelX + panelWidth + 30.f, panelY + panelHeight / 2.f - 20.f});
            window.draw(vsText);
            
            // Level selection hint box
            sf::RectangleShape hintBox({300.f, 50.f});
            hintBox.setPosition({418.f, 600.f});
            hintBox.setFillColor(sf::Color(50, 50, 80, 200));
            hintBox.setOutlineColor(sf::Color(200, 150, 50));
            hintBox.setOutlineThickness(2.f);
            window.draw(hintBox);
            
            sf::Text levelHint(font, "Press 3 for Boss Fight", 22);
            levelHint.setFillColor(sf::Color(255, 200, 100));
            levelHint.setPosition({445.f, 612.f});
            window.draw(levelHint);
            
            // Instructions at bottom
            sf::RectangleShape instructionBar({static_cast<float>(MAIN_SCREEN_WIDTH), 60.f});
            instructionBar.setPosition({0.f, static_cast<float>(MAIN_SCREEN_HEIGHT) - 80.f});
            instructionBar.setFillColor(sf::Color(20, 20, 40, 200));
            window.draw(instructionBar);
            
            sf::Text instructions(font, "< LEFT/RIGHT to select >     ENTER to confirm     ESC to go back", 22);
            instructions.setFillColor(sf::Color(200, 200, 200));
            instructions.setPosition({250.f, static_cast<float>(MAIN_SCREEN_HEIGHT) - 65.f});
            window.draw(instructions);
        }
        else if (state == DemoState::OVERWORLD) {
            // Draw overworld map background with texture
            if (hasOverworldBg) {
                sf::Sprite bgSprite(overworldBgTexture);
                // Scale to fit screen
                sf::Vector2u texSize = overworldBgTexture.getSize();
                bgSprite.setScale({static_cast<float>(MAIN_SCREEN_WIDTH) / texSize.x, 
                                   static_cast<float>(MAIN_SCREEN_HEIGHT) / texSize.y});
                window.draw(bgSprite);
            } else {
                sf::RectangleShape overworldBg({static_cast<float>(MAIN_SCREEN_WIDTH), static_cast<float>(MAIN_SCREEN_HEIGHT)});
                overworldBg.setFillColor(sf::Color(34, 139, 34));  // Forest green fallback
                window.draw(overworldBg);
            }
            
            // Draw a semi-transparent map overlay
            if (hasOverworldMap) {
                sf::Sprite mapSprite(overworldMapTexture);
                sf::Vector2u mapSize = overworldMapTexture.getSize();
                // Center the map
                float mapScale = std::min(static_cast<float>(MAIN_SCREEN_WIDTH - 100) / mapSize.x,
                                          static_cast<float>(MAIN_SCREEN_HEIGHT - 200) / mapSize.y);
                mapSprite.setScale({mapScale, mapScale});
                mapSprite.setPosition({(MAIN_SCREEN_WIDTH - mapSize.x * mapScale) / 2.f, 100.f});
                mapSprite.setColor(sf::Color(255, 255, 255, 180));
                window.draw(mapSprite);
            }
            
            // Draw paths between nodes (golden dotted line)
            sf::Color pathColor(255, 215, 0, 200);  // Gold path
            for (size_t i = 0; i < levelNodes.size() - 1; i++) {
                float dx = levelNodes[i+1].x - levelNodes[i].x;
                float dy = levelNodes[i+1].y - levelNodes[i].y;
                float dist = std::sqrt(dx*dx + dy*dy);
                int steps = static_cast<int>(dist / 15.f);
                for (int s = 0; s < steps; s++) {
                    float t = static_cast<float>(s) / steps;
                    sf::CircleShape dot(4.f);
                    dot.setOrigin({4.f, 4.f});
                    dot.setPosition({levelNodes[i].x + dx * t, levelNodes[i].y + dy * t});
                    dot.setFillColor(pathColor);
                    window.draw(dot);
                }
            }
            
            // Draw level nodes as simple colored circles
            for (size_t i = 0; i < levelNodes.size(); i++) {
                sf::CircleShape node(35.f);
                node.setOrigin({35.f, 35.f});
                node.setPosition({levelNodes[i].x, levelNodes[i].y});
                
                // Color based on type
                if (levelNodes[i].type == "level") {
                    node.setFillColor(sf::Color(70, 130, 180));  // Steel blue for levels
                } else if (levelNodes[i].type == "boss") {
                    node.setFillColor(sf::Color(178, 34, 34));   // Firebrick red for boss
                } else {
                    node.setFillColor(sf::Color(218, 165, 32));  // Golden for shop
                }
                
                // Highlight current node
                if (static_cast<int>(i) == currentNode) {
                    node.setOutlineColor(sf::Color::Yellow);
                    node.setOutlineThickness(5.f);
                    // Scale up selected node
                    node.setRadius(42.f);
                    node.setOrigin({42.f, 42.f});
                } else {
                    node.setOutlineColor(sf::Color::White);
                    node.setOutlineThickness(3.f);
                }
                window.draw(node);
                
                // Draw node label in decorative box
                sf::Text nodeLabel(font, levelNodes[i].name, 18);
                nodeLabel.setFillColor(sf::Color::White);
                nodeLabel.setStyle(sf::Text::Bold);
                sf::FloatRect textBounds = nodeLabel.getLocalBounds();
                float labelX = levelNodes[i].x - textBounds.size.x/2;
                float labelY = levelNodes[i].y + 55.f;
                
                // Label background
                sf::RectangleShape labelBg({textBounds.size.x + 16.f, textBounds.size.y + 10.f});
                labelBg.setPosition({labelX - 8.f, labelY - 2.f});
                labelBg.setFillColor(sf::Color(0, 0, 0, 150));
                labelBg.setOutlineColor(sf::Color(255, 215, 0, 150));
                labelBg.setOutlineThickness(2.f);
                window.draw(labelBg);
                
                nodeLabel.setPosition({labelX, labelY});
                window.draw(nodeLabel);
            }
            
            // Draw player character sprite on overworld
            if (selectedChar == 0 && cupheadTexture.getSize().x > 0) {
                cupheadSprite.setScale({1.5f, 1.5f});
                sf::FloatRect bounds = cupheadSprite.getLocalBounds();
                cupheadSprite.setOrigin({bounds.size.x / 2.f, bounds.size.y / 2.f});
                cupheadSprite.setPosition({overworldPlayerX, overworldPlayerY});
                window.draw(cupheadSprite);
            } else if (selectedChar == 1 && mugmanTexture.getSize().x > 0) {
                mugmanSprite.setScale({1.5f, 1.5f});
                sf::FloatRect bounds = mugmanSprite.getLocalBounds();
                mugmanSprite.setOrigin({bounds.size.x / 2.f, bounds.size.y / 2.f});
                mugmanSprite.setPosition({overworldPlayerX, overworldPlayerY});
                window.draw(mugmanSprite);
            } else {
                // Fallback circle
                sf::CircleShape overworldChar(25.f);
                overworldChar.setOrigin({25.f, 25.f});
                overworldChar.setPosition({overworldPlayerX, overworldPlayerY});
                if (selectedChar == 0) {
                    overworldChar.setFillColor(sf::Color::Red);
                } else {
                    overworldChar.setFillColor(sf::Color::Blue);
                }
                overworldChar.setOutlineColor(sf::Color::White);
                overworldChar.setOutlineThickness(3.f);
                window.draw(overworldChar);
            }
            
            // Draw character name below
            sf::Text charLabel(font, currentCharacter, 20);
            charLabel.setFillColor(sf::Color::White);
            charLabel.setStyle(sf::Text::Bold);
            charLabel.setOutlineColor(sf::Color::Black);
            charLabel.setOutlineThickness(2.f);
            sf::FloatRect charBounds = charLabel.getLocalBounds();
            charLabel.setPosition({overworldPlayerX - charBounds.size.x/2.f, overworldPlayerY + 40.f});
            window.draw(charLabel);
            
            // Draw decorative title banner
            sf::RectangleShape titleBanner({400.f, 70.f});
            titleBanner.setPosition({(MAIN_SCREEN_WIDTH - 400.f) / 2.f, 15.f});
            titleBanner.setFillColor(sf::Color(139, 69, 19, 220));  // Brown
            titleBanner.setOutlineColor(sf::Color(255, 215, 0));
            titleBanner.setOutlineThickness(3.f);
            window.draw(titleBanner);
            
            sf::Text overworldTitle(font, "INKWELL ISLE", 42);
            overworldTitle.setFillColor(sf::Color(255, 223, 128));
            overworldTitle.setOutlineColor(sf::Color(80, 40, 0));
            overworldTitle.setOutlineThickness(2.f);
            overworldTitle.setStyle(sf::Text::Bold);
            sf::FloatRect titleBounds = overworldTitle.getLocalBounds();
            overworldTitle.setPosition({(MAIN_SCREEN_WIDTH - titleBounds.size.x) / 2.f, 28.f});
            window.draw(overworldTitle);
            
            // Draw bottom instruction panel
            sf::RectangleShape instructPanel({static_cast<float>(MAIN_SCREEN_WIDTH), 100.f});
            instructPanel.setPosition({0.f, static_cast<float>(MAIN_SCREEN_HEIGHT) - 100.f});
            instructPanel.setFillColor(sf::Color(20, 15, 10, 220));
            window.draw(instructPanel);
            
            // Current selection indicator
            sf::Text selectionInfo(font, "> " + levelNodes[currentNode].name + " <", 32);
            selectionInfo.setFillColor(sf::Color(255, 215, 0));
            selectionInfo.setStyle(sf::Text::Bold);
            sf::FloatRect selBounds = selectionInfo.getLocalBounds();
            selectionInfo.setPosition({(MAIN_SCREEN_WIDTH - selBounds.size.x) / 2.f, static_cast<float>(MAIN_SCREEN_HEIGHT) - 90.f});
            window.draw(selectionInfo);
            
            // Draw instructions
            sf::Text owInstructions(font, "ARROWS: Move    ENTER: Enter Level    ESC: Back to Menu", 20);
            owInstructions.setFillColor(sf::Color(180, 180, 180));
            sf::FloatRect instBounds = owInstructions.getLocalBounds();
            owInstructions.setPosition({(MAIN_SCREEN_WIDTH - instBounds.size.x) / 2.f, static_cast<float>(MAIN_SCREEN_HEIGHT) - 40.f});
            window.draw(owInstructions);
        }
        else if (state == DemoState::SHOP) {
            // Shop background
            sf::RectangleShape shopBg({static_cast<float>(MAIN_SCREEN_WIDTH), static_cast<float>(MAIN_SCREEN_HEIGHT)});
            shopBg.setFillColor(sf::Color(40, 30, 20));
            window.draw(shopBg);
            
            // Shop title
            sf::Text shopTitle(font, "PORKRIND'S EMPORIUM", 48);
            shopTitle.setFillColor(sf::Color(255, 215, 0));
            shopTitle.setOutlineColor(sf::Color(100, 80, 0));
            shopTitle.setOutlineThickness(3.f);
            sf::FloatRect titleBounds = shopTitle.getLocalBounds();
            shopTitle.setPosition({(MAIN_SCREEN_WIDTH - titleBounds.size.x) / 2.f, 40.f});
            window.draw(shopTitle);
            
            // Coins display
            sf::Text coinsText(font, "Coins: " + std::to_string(coins), 28);
            coinsText.setFillColor(sf::Color::Yellow);
            coinsText.setPosition({MAIN_SCREEN_WIDTH - 200.f, 50.f});
            window.draw(coinsText);
            
            // Shop items
            float itemY = 150.f;
            for (size_t i = 0; i < shopItems.size(); i++) {
                // Item box
                sf::RectangleShape itemBox({600.f, 80.f});
                itemBox.setPosition({(MAIN_SCREEN_WIDTH - 600.f) / 2.f, itemY});
                
                bool isSelected = (static_cast<int>(i) == shopSelection);
                if (shopItems[i].purchased) {
                    itemBox.setFillColor(sf::Color(30, 60, 30));  // Green for purchased
                } else if (isSelected) {
                    itemBox.setFillColor(sf::Color(60, 50, 40));
                } else {
                    itemBox.setFillColor(sf::Color(50, 40, 30));
                }
                itemBox.setOutlineColor(isSelected ? sf::Color::Yellow : sf::Color(100, 80, 60));
                itemBox.setOutlineThickness(isSelected ? 4.f : 2.f);
                window.draw(itemBox);
                
                // Item name
                sf::Text itemName(font, shopItems[i].name, 26);
                itemName.setFillColor(sf::Color::White);
                itemName.setPosition({(MAIN_SCREEN_WIDTH - 600.f) / 2.f + 20.f, itemY + 10.f});
                window.draw(itemName);
                
                // Item description
                sf::Text itemDesc(font, shopItems[i].description, 18);
                itemDesc.setFillColor(sf::Color(180, 180, 180));
                itemDesc.setPosition({(MAIN_SCREEN_WIDTH - 600.f) / 2.f + 20.f, itemY + 45.f});
                window.draw(itemDesc);
                
                // Price or SOLD
                sf::Text priceText(font, shopItems[i].purchased ? "SOLD" : (std::to_string(shopItems[i].price) + " coins"), 22);
                priceText.setFillColor(shopItems[i].purchased ? sf::Color::Green : 
                                       (coins >= shopItems[i].price ? sf::Color::Yellow : sf::Color::Red));
                priceText.setPosition({(MAIN_SCREEN_WIDTH + 600.f) / 2.f - 130.f, itemY + 25.f});
                window.draw(priceText);
                
                itemY += 100.f;
            }
            
            // Instructions
            sf::Text shopInstr(font, "UP/DOWN: Select    ENTER: Buy    ESC: Leave Shop", 22);
            shopInstr.setFillColor(sf::Color(150, 150, 150));
            sf::FloatRect instrBounds = shopInstr.getLocalBounds();
            shopInstr.setPosition({(MAIN_SCREEN_WIDTH - instrBounds.size.x) / 2.f, static_cast<float>(MAIN_SCREEN_HEIGHT) - 60.f});
            window.draw(shopInstr);
        }
        else if (state == DemoState::PLAYING) {
            // Set game view for scrolling world
            window.setView(gameView);
            
            // Draw background (sky) - tiles across level
            if (bgSprite) {
                // Draw background multiple times to cover level
                for (float x = cameraX - MAIN_SCREEN_WIDTH; x < cameraX + MAIN_SCREEN_WIDTH * 2; x += MAIN_SCREEN_WIDTH) {
                    bgSprite->setPosition({x, 0.f});
                    window.draw(*bgSprite);
                }
            }
            
            // Draw level (platforms, enemies, etc.)
            if (level) {
                level->render(window);
            }
            
            // Draw ground with texture - tile across level
            if (groundSprite) {
                for (float x = 0; x < LEVEL_WIDTH; x += groundSprite->getLocalBounds().size.x) {
                    groundSprite->setPosition({x, GROUND_Y});
                    window.draw(*groundSprite);
                }
            } else {
                // Fallback to colored rectangle if texture failed
                sf::RectangleShape ground({LEVEL_WIDTH, 150.f});
                ground.setPosition({0.f, GROUND_Y});
                ground.setFillColor(sf::Color(101, 67, 33));
                window.draw(ground);
            }
            
            // Draw player
            if (player) {
                player->render(window);
            }
            
            // Switch to UI view for HUD (fixed on screen)
            window.setView(uiView);
            
            // Draw simple HUD - use colored shapes instead of placeholder textures
            if (player) {
                // HP Hearts - show current health (red = full, gray = empty)
                for (int i = 0; i < player->getMaxHealth(); i++) {
                    sf::CircleShape heart(15.f);
                    heart.setPosition({20.f + i * 40.f, 20.f});
                    if (i < player->getHealth()) {
                        heart.setFillColor(sf::Color::Red);  // Full heart
                    } else {
                        heart.setFillColor(sf::Color(80, 80, 80));  // Empty heart
                    }
                    heart.setOutlineColor(sf::Color::White);
                    heart.setOutlineThickness(2.f);
                    window.draw(heart);
                }
                
                // HP Label
                sf::Text hpLabel(font, "HP", 16);
                hpLabel.setFillColor(sf::Color::White);
                hpLabel.setPosition({20.f + player->getMaxHealth() * 40.f + 10.f, 25.f});
                window.draw(hpLabel);
                
                // Super cards as yellow rectangles
                for (int i = 0; i < player->getCards(); i++) {
                    sf::RectangleShape card({20.f, 30.f});
                    card.setPosition({20.f + i * 30.f, 60.f});
                    card.setFillColor(sf::Color::Yellow);
                    card.setOutlineColor(sf::Color::White);
                    card.setOutlineThickness(1.f);
                    window.draw(card);
                }
                
                // Show "SUPER READY" when meter is full, or super art status
                if (player->getDamageMultiplier() > 1.0f) {
                    // Cuphead's mega damage is active
                    sf::Text superText(font, "MEGA DAMAGE!", 18);
                    superText.setFillColor(sf::Color::Red);
                    superText.setOutlineColor(sf::Color::Yellow);
                    superText.setOutlineThickness(2.f);
                    superText.setPosition({180.f, 60.f});
                    window.draw(superText);
                } else if (player->isPlayerInvincible() && player->getCards() < 5) {
                    // Mugman's invincibility is active (from super, not damage)
                    sf::Text superText(font, "INVINCIBLE!", 18);
                    superText.setFillColor(sf::Color::Blue);
                    superText.setOutlineColor(sf::Color::White);
                    superText.setOutlineThickness(2.f);
                    superText.setPosition({180.f, 60.f});
                    window.draw(superText);
                } else if (player->hasFullMeter()) {
                    sf::Text superText(font, "V: SUPER READY!", 16);
                    superText.setFillColor(sf::Color::Green);
                    superText.setPosition({180.f, 65.f});
                    window.draw(superText);
                }
                
                // Display current weapon name
                Weapon* curWeapon = player->getCurrentWeapon();
                if (curWeapon) {
                    sf::Text weaponText(font, curWeapon->getName(), 20);
                    weaponText.setFillColor(sf::Color::White);
                    weaponText.setOutlineColor(sf::Color::Black);
                    weaponText.setOutlineThickness(1.f);
                    weaponText.setPosition({20.f, 100.f});
                    window.draw(weaponText);
                }
                
                // Display score
                sf::Text scoreText(font, "SCORE: " + std::to_string(scoreManager.getCurrentScore()), 24);
                scoreText.setFillColor(sf::Color::Yellow);
                scoreText.setOutlineColor(sf::Color::Black);
                scoreText.setOutlineThickness(2.f);
                scoreText.setPosition({static_cast<float>(MAIN_SCREEN_WIDTH) - 200.f, 20.f});
                window.draw(scoreText);
                
                // Weapon selection guide (bottom of screen)
                sf::Text weaponGuide(font, "1:Pea 2:Spread 3:Chaser 4:Lobber 5:Charge 6:Roundabout | TAB:Switch | Z:Shoot | Q:Switch Char", 14);
                weaponGuide.setFillColor(sf::Color(200, 200, 200));
                weaponGuide.setPosition({80.f, static_cast<float>(MAIN_SCREEN_HEIGHT) - 30.f});
                window.draw(weaponGuide);
                
                // Show current character name at top center
                sf::Text charText(font, "Playing as: " + currentCharacter, 20);
                charText.setFillColor(sf::Color::Cyan);
                charText.setOutlineColor(sf::Color::Black);
                charText.setOutlineThickness(1.f);
                charText.setPosition({static_cast<float>(MAIN_SCREEN_WIDTH)/2 - 80.f, 20.f});
                window.draw(charText);
            }
        }
        else if (state == DemoState::PAUSED) {
            // Use game view for paused game scene
            window.setView(gameView);
            
            // Draw the game behind the pause overlay
            if (level) level->render(window);
            if (groundSprite) {
                for (float x = 0; x < LEVEL_WIDTH; x += groundSprite->getLocalBounds().size.x) {
                    groundSprite->setPosition({x, GROUND_Y});
                    window.draw(*groundSprite);
                }
            }
            if (player) player->render(window);
            
            // Switch to UI view for pause overlay
            window.setView(uiView);
            
            sf::RectangleShape overlay({static_cast<float>(MAIN_SCREEN_WIDTH), static_cast<float>(MAIN_SCREEN_HEIGHT)});
            overlay.setFillColor(sf::Color(0, 0, 0, 150));
            window.draw(overlay);
            
            sf::Text pauseText(font, "PAUSED", 48);
            pauseText.setFillColor(sf::Color::White);
            pauseText.setPosition({480.f, 350.f});
            window.draw(pauseText);
            
            sf::Text resumeText(font, "Press ESC to Resume | R to Restart", 24);
            resumeText.setFillColor(sf::Color(200, 200, 200));
            resumeText.setPosition({380.f, 420.f});
            window.draw(resumeText);
        }
        else if (state == DemoState::GAME_OVER) {
            window.setView(uiView);  // Use UI view for game over screen
            
            sf::RectangleShape overlay({static_cast<float>(MAIN_SCREEN_WIDTH), static_cast<float>(MAIN_SCREEN_HEIGHT)});
            overlay.setFillColor(sf::Color(100, 0, 0, 200));
            window.draw(overlay);
            
            sf::Text gameOverText(font, "GAME OVER", 72);
            gameOverText.setFillColor(sf::Color::White);
            gameOverText.setOutlineColor(sf::Color::Black);
            gameOverText.setOutlineThickness(3.f);
            gameOverText.setPosition({380.f, 300.f});
            window.draw(gameOverText);
            
            sf::Text scoreText(font, "Final Score: " + std::to_string(scoreManager.getCurrentScore()), 36);
            scoreText.setFillColor(sf::Color::Yellow);
            scoreText.setPosition({420.f, 400.f});
            window.draw(scoreText);
            
            sf::Text restartText(font, "Press R to Restart | ESC for Main Menu", 24);
            restartText.setFillColor(sf::Color(200, 200, 200));
            restartText.setPosition({380.f, 500.f});
            window.draw(restartText);
            
            // Handle input for game over
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::R)) {
                state = DemoState::CHARACTER_SELECT;
                player.reset();
                level.reset();
                scoreManager.resetScore();
            }
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Escape)) {
                state = DemoState::MAIN_MENU;
                player.reset();
                level.reset();
                scoreManager.resetScore();
            }
        }
        else if (state == DemoState::LEVEL_COMPLETE) {
            sf::RectangleShape overlay({static_cast<float>(MAIN_SCREEN_WIDTH), static_cast<float>(MAIN_SCREEN_HEIGHT)});
            overlay.setFillColor(sf::Color(0, 100, 0, 200));
            window.draw(overlay);
            
            sf::Text completeText(font, "LEVEL COMPLETE!", 64);
            completeText.setFillColor(sf::Color::White);
            completeText.setOutlineColor(sf::Color::Black);
            completeText.setOutlineThickness(3.f);
            completeText.setPosition({320.f, 300.f});
            window.draw(completeText);
            
            sf::Text scoreText(font, "Final Score: " + std::to_string(scoreManager.getCurrentScore()), 36);
            scoreText.setFillColor(sf::Color::Yellow);
            scoreText.setPosition({420.f, 400.f});
            window.draw(scoreText);
            
            sf::Text continueText(font, "Press ENTER for Overworld | R to Replay", 24);
            continueText.setFillColor(sf::Color(200, 200, 200));
            continueText.setPosition({350.f, 500.f});
            window.draw(continueText);
            
            // Handle input for level complete
            static bool enterPressed = false;
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Enter)) {
                if (!enterPressed) {
                    // Mark level as completed and return to overworld
                    levelNodes[currentNode].completed = true;
                    state = DemoState::OVERWORLD;
                    player.reset();
                    level.reset();
                    enterPressed = true;
                }
            } else {
                enterPressed = false;
            }
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::R)) {
                state = DemoState::OVERWORLD;
                player.reset();
                level.reset();
                scoreManager.resetScore();
            }
        }
        
        window.display();
    }
}
