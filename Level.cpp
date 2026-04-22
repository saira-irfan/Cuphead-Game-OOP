/*
 * Level.cpp - Where all the action takes place!
 * 
 * This file manages our two playable levels:
 * 1. Forest Follies - A side-scrolling adventure through a dangerous forest
 *    with seven enemy types and the Acorn Maker mini-boss at the end!
 * 
 * 2. The Devil's Domain - An epic boss fight against The Devil himself
 *    with two phases and multiple transformation attacks!
 * 
 * The level also handles camera scrolling, platforms, and enemy spawning.
 */

#include "Level.h"
#include "PlaceholderAssets.h"
#include "CollisionManager.h"
#include "ScoreManager.h"
#include "Weapon.h"
#include <iostream>
#include <algorithm>
#include <cmath>

using namespace std;

// ==================================================
// Platforms - things you can stand on!
// ==================================================

Platform::Platform()
    : GameObject(), isOneWay(false), isCrumbling(false), crumbleTimer(0.f), isCrumbled(false) {
}

Platform::Platform(float x, float y, float w, float h, bool oneWay)
    : GameObject(), isOneWay(oneWay), isCrumbling(false), crumbleTimer(0.f), isCrumbled(false) {
    
    position = sf::Vector2f(x, y);
    width = w;
    height = h;
    
    texture = PlaceholderAssets::createPlatformTexture(static_cast<unsigned>(w), static_cast<unsigned>(h));
    sprite.emplace(texture);
    sprite->setPosition(position);
}

Platform::~Platform() {}

void Platform::update(float deltaTime) {
    if (isCrumbling && !isCrumbled) {
        crumbleTimer += deltaTime;
        if (crumbleTimer >= 1.0f) {
            isCrumbled = true;
            isActive = false;
        }
    }
}

void Platform::render(sf::RenderWindow& window) {
    // Platforms are invisible - they only provide collision
    // The visual ground is handled by the background/ground textures
    (void)window;  // Suppress unused warning
}

void Platform::startCrumble() {
    isCrumbling = true;
    crumbleTimer = 0.f;
}

// ==================================================
// Background - parallax scrolling layers for that 
// classic arcade feel!
// ==================================================

Background::Background() : levelWidth(3000.f) {}

Background::~Background() {
    layers.clear();
}

void Background::addLayer(const std::string& texturePath, float scrollSpeed) {
    Layer layer;
    layer.scrollSpeed = scrollSpeed;
    layer.currentOffset = 0.f;
    
    if (!layer.texture.loadFromFile(texturePath)) {
        std::cout << "Could not load background: " << texturePath << ", using placeholder\n";
        layer.texture = PlaceholderAssets::createBackgroundTexture(1136, 896);
    }
    
    layer.texture.setRepeated(true);
    
    layer.sprite1.emplace(layer.texture);
    layer.sprite1->setPosition(sf::Vector2f(0.f, 0.f));
    
    // Create second sprite for seamless scrolling
    layer.sprite2.emplace(layer.texture);
    layer.sprite2->setPosition(sf::Vector2f(static_cast<float>(layer.texture.getSize().x), 0.f));
    
    layers.push_back(std::move(layer));
}

void Background::update(float deltaTime, float cameraX) {
    for (auto& layer : layers) {
        layer.currentOffset += layer.scrollSpeed * deltaTime;
        
        float texWidth = static_cast<float>(layer.texture.getSize().x);
        
        // Wrap offset
        if (layer.currentOffset >= texWidth) {
            layer.currentOffset -= texWidth;
        }
        if (layer.currentOffset < 0.f) {
            layer.currentOffset += texWidth;
        }
        
        // Position sprites with parallax
        if (layer.sprite1) {
            layer.sprite1->setPosition(sf::Vector2f(-layer.currentOffset - cameraX * (layer.scrollSpeed / 100.f), 0.f));
        }
        if (layer.sprite2) {
            layer.sprite2->setPosition(sf::Vector2f(texWidth - layer.currentOffset - cameraX * (layer.scrollSpeed / 100.f), 0.f));
        }
    }
}

void Background::render(sf::RenderWindow& window) {
    for (auto& layer : layers) {
        if (layer.sprite1) {
            window.draw(*layer.sprite1);
        }
        if (layer.sprite2) {
            window.draw(*layer.sprite2);
        }
    }
}

// ==================================================
// Level Base Class - shared code for all levels
// ==================================================

Level::Level()
    : levelName("Unknown"), levelId(0), levelWidth(3000.f), levelHeight(896.f),
      groundLevel(800.f), cameraX(0.f), cameraY(0.f), player(nullptr),
      isCompleted(false), isFailed(false), levelTime(0.f), scoreManager(nullptr) {
    
    background = std::make_unique<Background>();
}

Level::Level(const std::string& name, int id)
    : levelName(name), levelId(id), levelWidth(3000.f), levelHeight(896.f),
      groundLevel(800.f), cameraX(0.f), cameraY(0.f), player(nullptr),
      isCompleted(false), isFailed(false), levelTime(0.f), scoreManager(nullptr) {
    
    background = std::make_unique<Background>();
}

Level::~Level() {
    platforms.clear();
    enemies.clear();
}

void Level::setPlayer(Player* p) {
    player = p;
    if (player) {
        // Use player's bounds to determine height
        sf::FloatRect bounds = player->getBounds();
        player->setPosition(100.f, groundLevel - bounds.size.y);
    }
}

void Level::updateCamera() {
    if (!player) return;
    
    sf::Vector2f playerPos = player->getPosition();
    
    float halfScreenWidth = 568.f;  // 1136/2
    
    // Follow player horizontally
    cameraX = playerPos.x - halfScreenWidth;
    
    // Clamp camera
    cameraX = std::max(0.f, std::min(cameraX, levelWidth - 1136.f));
    cameraY = 0.f;
}

void Level::handleCollisions() {
    checkPlatformCollisions();
    checkPlayerEnemyCollisions();
    checkProjectileCollisions();
}

void Level::checkPlatformCollisions() {
    if (!player) return;
    
    sf::FloatRect playerBounds = player->getBounds();
    sf::Vector2f playerVel = player->getVelocity();
    
    // Ground collision
    if (groundSprite) {
        sf::FloatRect groundBounds({0.f, groundLevel}, {levelWidth, 64.f});
        auto intersection = playerBounds.findIntersection(groundBounds);
        
        if (intersection && playerVel.y >= 0.f) {
            float playerBottom = playerBounds.position.y + playerBounds.size.y;
            if (playerBottom > groundLevel && playerBottom < groundLevel + 32.f) {
                player->setPosition(player->getPosition().x, groundLevel - playerBounds.size.y);
                // Player will handle onGround state in its own update
            }
        }
    }
    
    // Platform collisions
    for (auto& platform : platforms) {
        if (!platform || !platform->getActive()) continue;
        
        sf::FloatRect platBounds = platform->getBounds();
        auto intersection = playerBounds.findIntersection(platBounds);
        
        if (intersection) {
            float playerBottom = playerBounds.position.y + playerBounds.size.y;
            
            // Only land on top of platform
            if (platform->isOneWayPlatform()) {
                // One-way: Only collide when falling and mostly above platform
                if (playerVel.y >= 0.f && playerBottom <= platBounds.position.y + 15.f) {
                    player->setPosition(player->getPosition().x, platBounds.position.y - playerBounds.size.y);
                }
            } else {
                // Solid platform: Collide from all sides
                if (playerVel.y >= 0.f && playerBottom - 15.f <= platBounds.position.y) {
                    player->setPosition(player->getPosition().x, platBounds.position.y - playerBounds.size.y);
                }
            }
        }
    }
}

void Level::checkPlayerEnemyCollisions() {
    if (!player || player->isPlayerInvincible()) return;
    
    sf::FloatRect playerBounds = player->getBounds();
    
    for (auto& enemy : enemies) {
        if (!enemy || !enemy->getActive()) continue;
        
        sf::FloatRect enemyBounds = enemy->getBounds();
        auto intersection = playerBounds.findIntersection(enemyBounds);
        
        if (intersection) {
            player->takeDamage(1);
            
            if (scoreManager) {
                scoreManager->onPlayerDamaged();
            }
        }
    }
}

void Level::checkProjectileCollisions() {
    if (!player) return;
    
    sf::FloatRect playerBounds = player->getBounds();
    
    // Check all weapons, not just the current one - bullets mid-flight still count!
    for (int weaponIdx = 0; weaponIdx < 6; weaponIdx++) {
        Weapon* weapon = player->getWeaponByIndex(weaponIdx);
        if (!weapon) continue;
        
        auto& projectiles = weapon->getProjectiles();
        
        // Did any bullet hit an enemy? Let's find out!
        for (auto& proj : projectiles) {
            if (!proj || !proj->getActive()) continue;
            
            for (auto& enemy : enemies) {
                if (!enemy || !enemy->getActive()) continue;
                
                auto intersection = proj->getBounds().findIntersection(enemy->getBounds());
                if (intersection) {
                    // Apply damage (with Cuphead's mega damage multiplier if active)
                    float damage = proj->getDamage() * player->getDamageMultiplier();
                    bool wasAlive = enemy->getActive();
                    enemy->takeDamage(static_cast<int>(damage));
                    proj->setActive(false);
                    
                    // Sweet! Landing hits earns super cards!
                    static int hitCounter = 0;
                    hitCounter++;
                    if (hitCounter >= 10) {  // Every 10 hits = 1 card!
                        player->addCard(1);
                        hitCounter = 0;
                    }
                    
                    // Bonus card when you defeat an enemy!
                    if (wasAlive && !enemy->getActive()) {
                        player->addCard(1);  // Nice kill!
                        if (scoreManager) {
                            scoreManager->addScore(enemy->getScoreValue());
                        }
                    }
                    break;
                }
            }
        }
    }
    
    // Enemy projectiles hitting player
    for (auto& enemy : enemies) {
        if (!enemy || !enemy->getActive()) continue;
        
        auto& enemyProjectiles = enemy->getProjectiles();
        for (auto& proj : enemyProjectiles) {
            if (!proj || !proj->getActive()) continue;
            
            auto intersection = proj->getBounds().findIntersection(playerBounds);
            if (intersection && !player->isPlayerInvincible()) {
                player->takeDamage(proj->getDamage());
                proj->setActive(false);  // Deactivate projectile
                
                if (scoreManager) {
                    scoreManager->onPlayerDamaged();
                }
            }
        }
    }
}

void Level::completeLevel() {
    isCompleted = true;
    if (scoreManager) {
        scoreManager->onLevelComplete();
    }
}

void Level::failLevel() {
    isFailed = true;
}

// ==================================================
// Forest Follies - Level 1!
// A side-scrolling adventure with 7 enemy types
// and the Acorn Maker mini-boss at the end!
// ==================================================

ForestFollies::ForestFollies()
    : Level("Forest Follies", 1), acornMaker(nullptr), 
      acornMakerDefeated(false), acornMakerTriggerX(2000.f) {
    
    levelWidth = 3000.f;  // Shorter level for better gameplay
    groundLevel = 746.f;  // Match GROUND_Y from main
    
    // Add sky background layer
    background->addLayer("Data/background_sky.png", 10.f);
}

ForestFollies::~ForestFollies() {
    activeAcorns.clear();
    spawnPoints.clear();
}

void ForestFollies::load() {
    std::cout << "Loading Forest Follies - get ready for action!\n";
    
    // Setup background - try to load actual image
    background->setLevelWidth(levelWidth);
    
    // Ground sprite - try to load actual ground texture
    if (!groundTexture.loadFromFile("Data/ground.png")) {
        std::cout << "Could not load ground.png, using placeholder\n";
        groundTexture = PlaceholderAssets::createGroundTexture(static_cast<unsigned>(levelWidth), 150);
    }
    groundSprite.emplace(groundTexture);
    groundSprite->setPosition(sf::Vector2f(0.f, groundLevel));
    // Scale ground to fill width
    float groundScaleX = levelWidth / static_cast<float>(groundTexture.getSize().x);
    groundSprite->setScale({groundScaleX, 1.0f});
    
    // Setup platforms
    setupPlatforms();
    
    // Setup spawn points (enemies spawn as player progresses)
    setupSpawnPoints();
    
    // Load music - use available music file
    if (!levelMusic.openFromFile("Data/Audio/mus.ogg")) {
        std::cout << "Could not load music\n";
    } else {
        levelMusic.setLooping(true);
        levelMusic.setVolume(50.f);
        levelMusic.play();
    }
    
    std::cout << "Forest Follies ready! Good luck out there!\n";
}

void ForestFollies::unload() {
    levelMusic.stop();
    platforms.clear();
    enemies.clear();
    spawnPoints.clear();
    activeAcorns.clear();
    acornMaker.reset();
    acornMakerDefeated = false;
}

void ForestFollies::update(float deltaTime) {
    levelTime += deltaTime;
    
    // Update background
    if (background) {
        background->update(deltaTime, cameraX);
    }
    
    // Update platforms
    for (auto& platform : platforms) {
        if (platform) {
            platform->update(deltaTime);
        }
    }
    
    // Check spawn points based on player progress
    checkSpawnPoints();
    
    // Update enemies
    for (auto it = enemies.begin(); it != enemies.end();) {
        if (*it && (*it)->getActive()) {
            // Set target player for AI behaviors
            if (player) {
                (*it)->setTarget(player);
            }
            (*it)->update(deltaTime);
            ++it;
        } else {
            it = enemies.erase(it);
        }
    }
    
    // Update acorn maker if active
    if (acornMaker && acornMaker->getActive()) {
        if (player) {
            acornMaker->setTarget(player);
        }
        acornMaker->update(deltaTime);
        
        // Collect spawned acorns and add them to the enemies list
        while (acornMaker->hasPendingAcorns()) {
            auto acorn = acornMaker->popPendingAcorn();
            if (acorn) {
                acorn->setGroundLevel(groundLevel);
                if (player) acorn->setTarget(player);
                enemies.push_back(std::move(acorn));
            }
        }
        
        // Check health through the isAlive condition
        if (!acornMaker->getActive()) {
            acornMakerDefeated = true;
            if (scoreManager) {
                scoreManager->addScore(EnemyScore::ACORN_MAKER);
            }
        }
    }
    
    // Update camera
    updateCamera();
    
    // Handle collisions
    handleCollisions();
    
    // Check level progress
    checkLevelProgress();
    
    // Check player death
    if (player && player->getHealth() <= 0) {
        failLevel();
    }
}

void ForestFollies::render(sf::RenderWindow& window) {
    // Note: View is managed by main.cpp - we just draw in world coordinates
    
    // Draw background
    if (background) {
        background->render(window);
    }
    
    // Draw ground - tile across visible area
    if (groundSprite) {
        float texWidth = groundSprite->getLocalBounds().size.x;
        // Draw ground tiles from camera position
        float startX = std::floor(cameraX / texWidth) * texWidth;
        for (float x = startX - texWidth; x < cameraX + 1200.f; x += texWidth) {
            groundSprite->setPosition({x, groundLevel});
            window.draw(*groundSprite);
        }
    }
    
    // Draw platforms
    for (auto& platform : platforms) {
        if (platform) {
            platform->render(window);
        }
    }
    
    // Draw enemies
    for (auto& enemy : enemies) {
        if (enemy && enemy->getActive()) {
            enemy->render(window);
        }
    }
    
    // Draw acorn maker
    if (acornMaker && acornMaker->getActive()) {
        acornMaker->render(window);
    }
    
    // Player drawn by main.cpp
}

void ForestFollies::spawnEnemies() {
    // This function is called during load but we use spawn points instead
    // No enemies spawn at start - they spawn as player progresses
    setupSpawnPoints();
}

void ForestFollies::setupSpawnPoints() {
    // Clear any existing spawn points
    spawnPoints.clear();
    
    // Define spawn points throughout the level
    // Format: triggerX, enemyType, spawnX, spawnY, patrolMin, patrolMax
    // Enemies spawn ahead of the trigger point so player can see them coming
    
    // Section 1: Near start - spawn first enemy immediately
    spawnPoints.emplace_back(50.f, "DeadlyDaisy", 400.f, 100.f);  // Drops from sky early
    spawnPoints.emplace_back(150.f, "MurderousMushroom", 550.f, groundLevel - 50.f);
    
    // Section 2: (300-600)  
    spawnPoints.emplace_back(300.f, "DeadlyDaisy", 650.f, 100.f);
    spawnPoints.emplace_back(400.f, "TerribleTulip", 750.f, groundLevel - 70.f);
    
    // Section 3: (500-800)
    spawnPoints.emplace_back(500.f, "ToothyTerror", 850.f, groundLevel - 40.f);
    spawnPoints.emplace_back(600.f, "DeadlyDaisy", 950.f, 100.f);
    
    // Section 4: (700-1000)
    spawnPoints.emplace_back(700.f, "MurderousMushroom", 1050.f, groundLevel - 50.f);
    spawnPoints.emplace_back(800.f, "DeadlyDaisy", 1150.f, 100.f);
    
    // Section 5: (900-1200) - Platform section with blueberry
    spawnPoints.emplace_back(900.f, "BothersomeBlueberry", 1250.f, 460.f, 1200.f, 1400.f);
    spawnPoints.emplace_back(1000.f, "TerribleTulip", 1350.f, groundLevel - 70.f);
    
    // Section 6: (1100-1400)
    spawnPoints.emplace_back(1100.f, "MurderousMushroom", 1450.f, groundLevel - 50.f);
    spawnPoints.emplace_back(1200.f, "ToothyTerror", 1550.f, groundLevel - 40.f);
    spawnPoints.emplace_back(1300.f, "DeadlyDaisy", 1650.f, 100.f);
    
    // Section 7: (1400-1700)
    spawnPoints.emplace_back(1400.f, "TerribleTulip", 1750.f, groundLevel - 70.f);
    spawnPoints.emplace_back(1500.f, "MurderousMushroom", 1850.f, groundLevel - 50.f);
    spawnPoints.emplace_back(1600.f, "BothersomeBlueberry", 1950.f, 510.f, 1900.f, 2100.f);
    
    // Section 8: (1700-2000) - More enemies before mini-boss
    spawnPoints.emplace_back(1700.f, "DeadlyDaisy", 2050.f, 100.f);
    spawnPoints.emplace_back(1800.f, "ToothyTerror", 2150.f, groundLevel - 40.f);
    spawnPoints.emplace_back(1900.f, "MurderousMushroom", 2250.f, groundLevel - 50.f);
    
    // Acorn Maker mini-boss at around 2000
    acornMakerTriggerX = 2000.f;
}

void ForestFollies::checkSpawnPoints() {
    if (!player) return;
    
    float playerX = player->getPosition().x;
    
    // Check each spawn point
    for (auto& sp : spawnPoints) {
        if (sp.triggered) continue;  // Already spawned
        
        // Trigger when player reaches the trigger point
        if (playerX >= sp.triggerX) {
            sp.triggered = true;
            
            std::unique_ptr<Enemy> newEnemy;
            
            if (sp.enemyType == "DeadlyDaisy") {
                auto daisy = std::make_unique<DeadlyDaisy>(sp.spawnX, sp.spawnY);
                daisy->setGroundLevel(groundLevel);
                newEnemy = std::move(daisy);
            }
            else if (sp.enemyType == "MurderousMushroom") {
                auto mushroom = std::make_unique<MurderousMushroom>(sp.spawnX, sp.spawnY);
                mushroom->setGroundLevel(groundLevel);
                newEnemy = std::move(mushroom);
            }
            else if (sp.enemyType == "TerribleTulip") {
                auto tulip = std::make_unique<TerribleTulip>(sp.spawnX, sp.spawnY);
                tulip->setGroundLevel(groundLevel);
                newEnemy = std::move(tulip);
            }
            else if (sp.enemyType == "ToothyTerror") {
                auto toothy = std::make_unique<ToothyTerror>(sp.spawnX, sp.spawnY);
                toothy->setGroundLevel(groundLevel);
                newEnemy = std::move(toothy);
            }
            else if (sp.enemyType == "BothersomeBlueberry") {
                auto blueberry = std::make_unique<BothersomeBlueberry>(sp.spawnX, sp.spawnY, sp.patrolMin, sp.patrolMax);
                blueberry->setGroundLevel(sp.spawnY + 40.f);  // Platform level
                newEnemy = std::move(blueberry);
            }
            
            if (newEnemy) {
                if (player) newEnemy->setTarget(player);
                enemies.push_back(std::move(newEnemy));
                std::cout << "Spawned " << sp.enemyType << " at " << sp.spawnX << "\n";
            }
        }
    }
    
    // Check acorn maker trigger
    if (!acornMaker && playerX >= acornMakerTriggerX) {
        acornMaker = std::make_unique<AcornMaker>(playerX + 400.f, groundLevel - 120.f);
        acornMaker->setGroundLevel(groundLevel);
        if (player) acornMaker->setTarget(player);
        std::cout << "Uh oh! Acorn Maker mini-boss appeared!\n";
    }
}

void ForestFollies::setupPlatforms() {
    // Floating platforms throughout level - positioned to match spawn points
    platforms.push_back(std::make_unique<Platform>(650.f, 600.f, 150.f, 32.f, true));
    platforms.push_back(std::make_unique<Platform>(1000.f, 550.f, 150.f, 32.f, true));
    platforms.push_back(std::make_unique<Platform>(1400.f, 500.f, 150.f, 32.f, true));
    platforms.push_back(std::make_unique<Platform>(1800.f, 600.f, 200.f, 32.f, true));
    platforms.push_back(std::make_unique<Platform>(2150.f, 500.f, 200.f, 32.f, true));  // Blueberry platform
    platforms.push_back(std::make_unique<Platform>(2600.f, 550.f, 200.f, 32.f, true));
    platforms.push_back(std::make_unique<Platform>(3000.f, 600.f, 200.f, 32.f, true));
    platforms.push_back(std::make_unique<Platform>(3450.f, 550.f, 200.f, 32.f, true));  // Blueberry platform
    platforms.push_back(std::make_unique<Platform>(3800.f, 500.f, 150.f, 32.f, true));
    platforms.push_back(std::make_unique<Platform>(4200.f, 600.f, 200.f, 32.f, true));
}

void ForestFollies::checkLevelProgress() {
    if (!player) return;
    
    // Level complete when reaching end and acorn maker defeated
    if (player->getPosition().x >= levelWidth - 100.f && acornMakerDefeated) {
        completeLevel();
    }
    
    // Alternate win: Reach end without acorn maker (if it wasn't spawned or destroyed)
    if (player->getPosition().x >= levelWidth - 100.f && acornMaker && !acornMaker->getActive()) {
        completeLevel();
    }
}

// ==================================================
// The Devil's Domain - Level 2 (Boss Fight!)
// Face The Devil in an epic two-phase battle!
// ==================================================

BossLevel::BossLevel()
    : Level("The Devil's Domain", 2), devil(nullptr),
      currentBossPhase(BossPhase::PHASE_ONE), phase1Complete(false),
      phase2Complete(false), arenaTransitioned(false) {
    
    levelWidth = 1136.f;  // Single screen for boss
    groundLevel = 800.f;
}

BossLevel::~BossLevel() {
    crumblingPlatforms.clear();
}

void BossLevel::load() {
    std::cout << "Entering The Devil's Domain... prepare yourself!\n";
    
    // Ground sprite
    groundTexture = PlaceholderAssets::createGroundTexture(static_cast<unsigned>(levelWidth), 64);
    groundSprite.emplace(groundTexture);
    groundSprite->setPosition(sf::Vector2f(0.f, groundLevel));
    
    // Setup initial arena
    setupPhase1Arena();
    
    // Spawn the devil
    spawnEnemies();
    
    // Load boss music
    if (!levelMusic.openFromFile("Data/Audio/boss_music.ogg")) {
        std::cout << "Could not load boss music\n";
    } else {
        levelMusic.setLooping(true);
        levelMusic.setVolume(60.f);
        levelMusic.play();
    }
    
    std::cout << "Boss arena ready - may the odds be in your favor!\n";
}

void BossLevel::unload() {
    levelMusic.stop();
    platforms.clear();
    enemies.clear();
    crumblingPlatforms.clear();
    devil.reset();
}

void BossLevel::update(float deltaTime) {
    levelTime += deltaTime;
    
    // Update background
    if (background) {
        background->update(deltaTime, 0.f);
    }
    
    // Update platforms
    for (auto& platform : platforms) {
        if (platform) {
            platform->update(deltaTime);
        }
    }
    
    // Update devil boss
    if (devil && devil->getActive()) {
        // Set target player for AI
        if (player) {
            devil->setTarget(player);
        }
        devil->update(deltaTime);
        
        // Get boss projectiles and check collisions
        auto& bossProjectiles = devil->getProjectiles();
        
        // Check player projectiles hitting boss
        if (player) {
            Weapon* weapon = player->getCurrentWeapon();
            if (weapon) {
                auto& projectiles = weapon->getProjectiles();
                
                for (auto& proj : projectiles) {
                    if (!proj || !proj->getActive()) continue;
                    
                    auto intersection = proj->getBounds().findIntersection(devil->getBounds());
                    if (intersection) {
                        devil->takeDamage(proj->getDamage());
                        proj->setActive(false);
                    }
                }
            }
            
            // Check boss projectiles hitting player
            for (auto& proj : bossProjectiles) {
                if (!proj || !proj->getActive()) continue;
                
                auto intersection = proj->getBounds().findIntersection(player->getBounds());
                if (intersection && !player->isPlayerInvincible()) {
                    player->takeDamage(proj->getDamage());
                    proj->setActive(false);
                    
                    if (scoreManager) {
                        scoreManager->onPlayerDamaged();
                    }
                }
            }
            
            // Check player-boss collision
            if (!player->isPlayerInvincible()) {
                auto collision = player->getBounds().findIntersection(devil->getBounds());
                if (collision) {
                    player->takeDamage(1);
                    if (scoreManager) {
                        scoreManager->onPlayerDamaged();
                    }
                }
            }
        }
    }
    
    // Check boss state and phase transitions
    checkBossState();
    
    // Handle collisions
    handleCollisions();
    
    // Check player death
    if (player && player->getHealth() <= 0) {
        failLevel();
    }
}

void BossLevel::render(sf::RenderWindow& window) {
    // Boss level doesn't scroll
    
    // Draw background
    if (background) {
        background->render(window);
    }
    
    // Draw ground
    if (groundSprite) {
        window.draw(*groundSprite);
    }
    
    // Draw platforms
    for (auto& platform : platforms) {
        if (platform) {
            platform->render(window);
        }
    }
    
    // Draw devil boss
    if (devil && devil->getActive()) {
        devil->render(window);
        
        // Draw boss health bar
        // Get health from devil's state
        BossPhase phase = devil->getCurrentPhase();
        float healthPercent = (phase == BossPhase::DEFEATED) ? 0.f : 
            ((phase == BossPhase::PHASE_TWO) ? 0.5f : 1.0f);
        
        sf::RectangleShape bgBar(sf::Vector2f(400.f, 20.f));
        bgBar.setPosition(sf::Vector2f(368.f, 50.f));
        bgBar.setFillColor(sf::Color(50, 50, 50));
        bgBar.setOutlineColor(sf::Color::White);
        bgBar.setOutlineThickness(2.f);
        window.draw(bgBar);
        
        sf::RectangleShape healthBar(sf::Vector2f(400.f * healthPercent, 20.f));
        healthBar.setPosition(sf::Vector2f(368.f, 50.f));
        healthBar.setFillColor(sf::Color::Red);
        window.draw(healthBar);
    }
}

void BossLevel::spawnEnemies() {
    // Spawn The Devil boss
    devil = std::make_unique<TheDevil>(800.f, 300.f);
}

void BossLevel::setupPhase1Arena() {
    // Phase 1: Standard arena with some platforms
    platforms.push_back(std::make_unique<Platform>(100.f, 600.f, 150.f, 32.f, true));
    platforms.push_back(std::make_unique<Platform>(450.f, 500.f, 200.f, 32.f, true));
    platforms.push_back(std::make_unique<Platform>(850.f, 600.f, 150.f, 32.f, true));
}

void BossLevel::setupPhase2Arena() {
    // Phase 2: Add more platforms, some crumbling
    platforms.push_back(std::make_unique<Platform>(200.f, 450.f, 100.f, 32.f, true));
    platforms.push_back(std::make_unique<Platform>(600.f, 350.f, 150.f, 32.f, true));
    platforms.push_back(std::make_unique<Platform>(900.f, 450.f, 100.f, 32.f, true));
}

void BossLevel::transitionArena() {
    if (!arenaTransitioned) {
        setupPhase2Arena();
        arenaTransitioned = true;
    }
}

void BossLevel::checkBossState() {
    if (!devil) return;
    
    BossPhase newPhase = devil->getCurrentPhase();
    
    // Phase transition detection
    if (newPhase != currentBossPhase) {
        if (newPhase == BossPhase::PHASE_TWO && !phase1Complete) {
            phase1Complete = true;
            transitionArena();
            if (scoreManager) {
                scoreManager->onBossPhaseComplete(1);
            }
        }
        currentBossPhase = newPhase;
    }
    
    // Boss defeated
    if (newPhase == BossPhase::DEFEATED || !devil->getActive()) {
        if (!phase2Complete) {
            phase2Complete = true;
            if (scoreManager) {
                scoreManager->onBossPhaseComplete(2);
            }
        }
        completeLevel();
    }
}

// ==================================================
// Level Manager - keeps track of all levels
// ==================================================

LevelManager::LevelManager()
    : currentLevelIndex(0), activeLevel(nullptr), player(nullptr), scoreManager(nullptr) {
}

LevelManager::~LevelManager() {
    levels.clear();
}

void LevelManager::addLevel(std::unique_ptr<Level> level) {
    if (level) {
        levels.push_back(std::move(level));
    }
}

void LevelManager::loadLevel(int index) {
    if (index < 0 || index >= static_cast<int>(levels.size())) {
        std::cout << "Invalid level index: " << index << "\n";
        return;
    }
    
    // Unload current level
    if (activeLevel) {
        activeLevel->unload();
    }
    
    currentLevelIndex = index;
    activeLevel = levels[currentLevelIndex].get();
    
    // Set player and score manager
    if (player) {
        activeLevel->setPlayer(player);
    }
    if (scoreManager) {
        activeLevel->setScoreManager(scoreManager);
    }
    
    // Load the level
    activeLevel->load();
}

void LevelManager::loadNextLevel() {
    if (hasMoreLevels()) {
        loadLevel(currentLevelIndex + 1);
    }
}

void LevelManager::restartCurrentLevel() {
    if (activeLevel) {
        activeLevel->unload();
        activeLevel->load();
        
        if (player) {
            activeLevel->setPlayer(player);
        }
        if (scoreManager) {
            scoreManager->resetForNewLevel();
        }
    }
}
