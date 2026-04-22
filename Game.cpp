/*
 * Game.cpp - The main game loop that ties everything together!
 * 
 * This is command central - it handles game states, processes input,
 * updates all game objects, and renders everything to the screen.
 * From the main menu to boss fights, it's all orchestrated from here.
 * 
 * Controls:
 * - Arrow keys/WASD: Move  - Z: Shoot  - Space: Jump
 * - X: Parry  - C: EX Move  - V: Super Art  - Shift: Dash
 */

#include "Game.h"
#include "Player.h"
#include "Enemy.h"
#include "Boss.h"
#include "Level.h"
#include "Menu.h"
#include "UI.h"
#include "ScoreManager.h"
#include "GameState.h"

#include <iostream>
#include <memory>
#include <cmath>

using namespace std;

// Note: We use Game.h constants, so no need to redefine them here

Game::Game() 
    : window(sf::VideoMode({static_cast<unsigned int>(SCREEN_WIDTH), static_cast<unsigned int>(SCREEN_HEIGHT)}), "Cuphead Clone - OOP Final Project"),
      currentState(GameState::MAIN_MENU), previousState(GameState::MAIN_MENU),
      selectedCharacter(0), deltaTime(0.f), isRunning(true), isPaused(false) {
    
    window.setVerticalSyncEnabled(true);
    window.setFramerateLimit(60);
}

Game::~Game() {
}

void Game::run() {
    sf::Clock clock;
    
    // Initialize menus
    menu = std::make_unique<MainMenu>();
    menu->load();
    menu->setActive(true);
    
    while (window.isOpen() && isRunning) {
        deltaTime = clock.restart().asSeconds();
        if (deltaTime > 0.1f) deltaTime = 0.1f;
        
        processEvents();
        update(deltaTime);
        render();
    }
}

void Game::processEvents() {
    while (const auto event = window.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            window.close();
            return;
        }
        
        if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
            if (keyPressed->code == sf::Keyboard::Key::Escape) {
                if (currentState == GameState::PLAYING_LEVEL || currentState == GameState::BOSS_FIGHT) {
                    pauseGame();
                } else if (currentState == GameState::PAUSED) {
                    resumeGame();
                } else if (currentState == GameState::MAIN_MENU) {
                    window.close();
                    return;
                }
            }
        }
        
        if (menu && menu->getActive()) {
            menu->handleInput(*event);
        }
    }
    
    // Handle real-time input for gameplay
    if (currentState == GameState::PLAYING_LEVEL || currentState == GameState::BOSS_FIGHT) {
        if (player && !isPaused) {
            // Movement
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left) || 
                sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A)) {
                player->moveLeft();
            } else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right) || 
                       sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D)) {
                player->moveRight();
            } else {
                player->stopMoving();
            }
            
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space)) {
                player->jump();
            }
            
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Z)) {
                player->shoot();
            } else {
                player->stopShooting();
            }
            
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LShift)) {
                player->dash();
            }
            
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::X)) {
                player->parry();
            }
            
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::C)) {
                player->executeEXMove();
            }
            
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::V)) {
                player->activateSuperArt();
            }
            
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Tab)) {
                player->switchWeapon();
            }
            
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down) || 
                sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S)) {
                player->duck();
            } else {
                player->standUp();
            }
        }
    }
}

void Game::update(float dt) {
    switch (currentState) {
        case GameState::MAIN_MENU:
        case GameState::CHARACTER_SELECT:
        case GameState::OVERWORLD:
            if (menu) menu->update(dt);
            break;
            
        case GameState::PLAYING_LEVEL:
        case GameState::BOSS_FIGHT:
            if (!isPaused) {
                if (player) player->update(dt);
                if (currentLevel) {
                    currentLevel->update(dt);
                    
                    if (player && player->isDead()) {
                        changeState(GameState::GAME_OVER);
                    } else if (currentLevel->isLevelCompleted()) {
                        changeState(GameState::VICTORY);
                    }
                }
            }
            break;
            
        case GameState::PAUSED:
        case GameState::GAME_OVER:
        case GameState::VICTORY:
            if (menu) menu->update(dt);
            break;
    }
}

void Game::render() {
    window.clear(sf::Color(135, 206, 235));
    
    switch (currentState) {
        case GameState::MAIN_MENU:
        case GameState::CHARACTER_SELECT:
        case GameState::OVERWORLD:
            if (menu) menu->render(window);
            break;
            
        case GameState::PLAYING_LEVEL:
        case GameState::BOSS_FIGHT:
            if (currentLevel) currentLevel->render(window);
            if (player) player->render(window);
            break;
            
        case GameState::PAUSED:
            if (currentLevel) currentLevel->render(window);
            if (player) player->render(window);
            if (menu) menu->render(window);
            break;
            
        case GameState::GAME_OVER:
        case GameState::VICTORY:
            if (menu) menu->render(window);
            break;
    }
    
    window.display();
}

void Game::changeState(GameState newState) {
    previousState = currentState;
    currentState = newState;
    
    switch (newState) {
        case GameState::MAIN_MENU:
            menu = std::make_unique<MainMenu>();
            menu->load();
            menu->setActive(true);
            if (auto* mainMenu = dynamic_cast<MainMenu*>(menu.get())) {
                mainMenu->setStartCallback([this]() {
                    changeState(GameState::CHARACTER_SELECT);
                });
                mainMenu->setExitCallback([this]() {
                    isRunning = false;
                });
            }
            break;
            
        case GameState::CHARACTER_SELECT:
            {
                auto charSelect = std::make_unique<CharacterSelectMenu>();
                charSelect->load();
                charSelect->setActive(true);
                charSelect->setCharacterSelectedCallback([this](int charId) {
                    selectCharacter(charId);
                    changeState(GameState::OVERWORLD);
                });
                menu = std::move(charSelect);
            }
            break;
            
        case GameState::OVERWORLD:
            {
                auto overworldMenu = std::make_unique<OverworldMenu>();
                overworldMenu->load();
                overworldMenu->setActive(true);
                overworldMenu->setLevelSelectedCallback([this](int levelId) {
                    loadLevel(levelId);
                    changeState(GameState::PLAYING_LEVEL);
                });
                menu = std::move(overworldMenu);
            }
            break;
            
        case GameState::PLAYING_LEVEL:
            menu.reset();
            isPaused = false;
            break;
            
        case GameState::PAUSED:
            {
                auto pauseMenu = std::make_unique<PauseMenu>();
                pauseMenu->load();
                pauseMenu->setActive(true);
                pauseMenu->setResumeCallback([this]() { resumeGame(); });
                pauseMenu->setQuitCallback([this]() { changeState(GameState::MAIN_MENU); });
                pauseMenu->setRestartCallback([this]() { restartLevel(); });
                pauseMenu->setRewindCallback([this]() { rewind(); resumeGame(); });
                menu = std::move(pauseMenu);
            }
            break;
            
        case GameState::GAME_OVER:
            {
                auto gameOverMenu = std::make_unique<GameOverMenu>();
                gameOverMenu->load();
                gameOverMenu->setActive(true);
                gameOverMenu->setRetryCallback([this]() { restartLevel(); });
                gameOverMenu->setQuitCallback([this]() { changeState(GameState::MAIN_MENU); });
                menu = std::move(gameOverMenu);
            }
            break;
            
        case GameState::VICTORY:
            {
                auto victoryMenu = std::make_unique<VictoryMenu>();
                victoryMenu->load();
                victoryMenu->setActive(true);
                victoryMenu->setContinueCallback([this]() { changeState(GameState::OVERWORLD); });
                victoryMenu->setMainMenuCallback([this]() { changeState(GameState::MAIN_MENU); });
                menu = std::move(victoryMenu);
            }
            break;
            
        default:
            break;
    }
}

void Game::pauseGame() {
    if (currentState == GameState::PLAYING_LEVEL || currentState == GameState::BOSS_FIGHT) {
        isPaused = true;
        changeState(GameState::PAUSED);
    }
}

void Game::resumeGame() {
    isPaused = false;
    currentState = previousState;
    menu.reset();
}

void Game::restartLevel() {
    if (player) {
        player->respawn();
        player->setPosition(100.f, static_cast<float>(SCREEN_HEIGHT - 200));
    }
    isPaused = false;
    currentState = GameState::PLAYING_LEVEL;
    menu.reset();
}

void Game::saveGame() {
    // TODO: Hook this up to the save system!
}

void Game::loadGame() {
    // TODO: Load a saved game file
}

void Game::rewind() {
    // TODO: Implement the cool rewind feature
}

void Game::selectCharacter(int characterId) {
    selectedCharacter = characterId;
    
    if (characterId == 0) {
        player = std::make_unique<Cuphead>(100.f, static_cast<float>(SCREEN_HEIGHT - 200));
    } else {
        player = std::make_unique<Mugman>(100.f, static_cast<float>(SCREEN_HEIGHT - 200));
    }
    
    player->setupAnimations();
}

void Game::switchCharacter() {
    sf::Vector2f pos = player ? player->getPosition() : sf::Vector2f(100.f, static_cast<float>(SCREEN_HEIGHT - 200));
    int newChar = (selectedCharacter == 0) ? 1 : 0;
    selectCharacter(newChar);
    player->setPosition(pos.x, pos.y);
}

void Game::loadLevel(int levelId) {
    if (levelId == 1) {
        currentLevel = std::make_unique<ForestFollies>();
    } else if (levelId == 2) {
        currentLevel = std::make_unique<BossLevel>();
    }
    
    if (currentLevel) {
        currentLevel->load();
        currentLevel->setPlayer(player.get());
    }
}

void Game::startBossFight() {
    changeState(GameState::BOSS_FIGHT);
}
