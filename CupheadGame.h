// CupheadGame.h - Master Header File
// Include this file to get all game components

#ifndef CUPHEADGAME_H
#define CUPHEADGAME_H

// Standard library includes
#include <iostream>
#include <vector>
#include <memory>
#include <string>
#include <map>
#include <cmath>
#include <fstream>
#include <algorithm>
#include <functional>
#include <random>
#include <chrono>

// SFML includes (allowed classes only)
#include "SFML/Graphics.hpp"
#include "SFML/Audio.hpp"

// Game includes
#include "Game.h"
#include "GameObject.h"
#include "Animation.h"
#include "Player.h"
#include "Weapon.h"
#include "Projectile.h"
#include "Enemy.h"
#include "Boss.h"
#include "Level.h"
#include "Menu.h"
#include "UI.h"
#include "GameState.h"
#include "ScoreManager.h"
#include "SoundManager.h"
#include "CollisionManager.h"

// Game constants
namespace GameConstants {
    // Screen dimensions
    const int SCREEN_WIDTH = 1136;
    const int SCREEN_HEIGHT = 896;
    const float GROUND_Y = 750.0f;
    
    // Frame rate
    const float TARGET_FPS = 60.0f;
    const float FRAME_TIME = 1.0f / TARGET_FPS;
    
    // Physics
    const float GRAVITY = 1500.0f;
    const float MAX_FALL_SPEED = 800.0f;
    
    // Player
    const float PLAYER_SPEED = 300.0f;
    const float PLAYER_JUMP_FORCE = 600.0f;
    const float PLAYER_DASH_SPEED = 500.0f;
    const float PLAYER_DASH_DURATION = 0.3f;
    const float PLAYER_INVINCIBILITY_TIME = 1.5f;
    const int PLAYER_MAX_LIVES = 3;
    
    // Super Meter
    const int MAX_SUPER_CARDS = 5;
    const float SUPER_CHARGE_PER_HIT = 0.1f;
    const float PARRY_SUPER_CHARGE = 1.0f;
    
    // Rewind
    const float REWIND_DURATION = 10.0f;
    const float REWIND_SNAPSHOT_INTERVAL = 0.1f;
}

/*
 * OOP PRINCIPLES USED IN THIS PROJECT:
 * ====================================
 * 
 * 1. INHERITANCE:
 *    - GameObject is the base class for all game entities
 *    - Player -> Cuphead, Mugman (derived with unique abilities)
 *    - Weapon -> 6 different weapon types
 *    - Enemy -> 7 different enemy types
 *    - Projectile -> Multiple projectile types
 *    - UIElement -> Different UI component types
 *    - Level -> ForestFollies, BossLevel
 *    - Menu -> MainMenu, CharacterSelect, etc.
 * 
 * 2. POLYMORPHISM:
 *    - Virtual update() and render() methods
 *    - Player* pointer can point to Cuphead or Mugman
 *    - Enemy* pointer can point to any enemy type
 *    - Weapon* pointer can point to any weapon type
 * 
 * 3. COMPOSITION:
 *    - Game HAS-A Player, Level, Menu, UI (owns them)
 *    - Player HAS-A Animation, Weapon (owns them)
 *    - Level HAS-A collection of Enemies (owns them)
 *    - GameHUD HAS-A multiple UIElements (owns them)
 * 
 * 4. AGGREGATION:
 *    - Level references Player (doesn't own)
 *    - Enemies reference target Player (doesn't own)
 *    - ChaserProjectile references target Enemy (doesn't own)
 * 
 * 5. ASSOCIATION:
 *    - Game uses ScoreManager (singleton)
 *    - Game uses SoundManager (singleton)
 *    - Game uses GameStateManager (singleton)
 * 
 * 6. ENCAPSULATION:
 *    - All class members are private with public getters/setters
 *    - Internal implementation hidden behind interfaces
 * 
 * 7. ABSTRACTION:
 *    - Abstract base classes define interfaces
 *    - Implementation details hidden in derived classes
 */

#endif // CUPHEADGAME_H
