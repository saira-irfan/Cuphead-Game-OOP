/*
 * Player.cpp - Where the magic happens for Cuphead & Mugman!
 * 
 * This handles everything our heroes can do: running, jumping, shooting,
 * parrying pink objects, and unleashing devastating super arts!
 * Both characters have the same moves but different super abilities.
 * Cuphead gets mega damage, Mugman gets invincibility - pick your fave!
 */

#include "Player.h"
#include "Weapon.h"
#include <iostream>
#include <cmath>

using namespace std;

// --- Player Base Class: All the moves both characters share ---==================

Player::Player() 
    : GameObject(0, 0), lives(3), maxLives(3), health(3), maxHealth(3),
      superMeter(0), moveSpeed(350.0f), jumpStrength(-600.0f), gravity(35.0f),
      terminalVelocity(800.0f), onGround(false), isJumping(false), canDoubleJump(false),
      isShooting(false), isLocked(false), canParry(true), isInvincible(false),
      invincibilityTimer(0.f), invincibilityDuration(2.0f),
      currentState(PlayerState::IDLE), previousState(PlayerState::IDLE),
      aimDirection(AimDirection::RIGHT), facingRight(true),
      currentWeapon(nullptr), secondaryWeapon(nullptr), activeWeaponSlot(0),
      groundLevel(746), hitTimer(0.f), dashTimer(0.f),
      dashCooldown(1.0f), superArtTimer(0.f), superArtDuration(0.f) {
    
    setTag("player");
    setDimensions(64, 64);
}

Player::Player(float x, float y) 
    : GameObject(x, y), lives(3), maxLives(3), health(3), maxHealth(3),
      superMeter(0), moveSpeed(350.0f), jumpStrength(-600.0f), gravity(35.0f),
      terminalVelocity(800.0f), onGround(false), isJumping(false), canDoubleJump(false),
      isShooting(false), isLocked(false), canParry(true), isInvincible(false),
      invincibilityTimer(0.f), invincibilityDuration(2.0f),
      currentState(PlayerState::IDLE), previousState(PlayerState::IDLE),
      aimDirection(AimDirection::RIGHT), facingRight(true),
      currentWeapon(nullptr), secondaryWeapon(nullptr), activeWeaponSlot(0),
      groundLevel(746), hitTimer(0.f), dashTimer(0.f),
      dashCooldown(1.0f), superArtTimer(0.f), superArtDuration(0.f) {
    
    setTag("player");
    setDimensions(64, 64);
}

Player::~Player() {
    // Gotta clean up our weapons - no memory leaks allowed!
    for (int i = 0; i < 6; i++) {
        delete ownedWeapons[i];
        ownedWeapons[i] = nullptr;
    }
}

void Player::update(float deltaTime) {
    if (!isActive) return;
    
    updateTimers(deltaTime);
    updateMovement(deltaTime);
    updateCombat(deltaTime);
    updateAnimation(deltaTime);
    
    // Update all owned weapons (they manage their projectiles)
    for (int i = 0; i < 6; i++) {
        if (ownedWeapons[i]) {
            ownedWeapons[i]->update(deltaTime);
        }
    }
    
    // Update sprite position if sprite exists
    if (sprite) {
        sprite->setPosition(position);
        
        // Flip the sprite based on which way we're facing
        if (facingRight) {
            sprite->setScale({0.75f, 0.75f});
        } else {
            sprite->setScale({-0.75f, 0.75f});
            sprite->setOrigin({width, 0});
        }
    }
}

void Player::render(sf::RenderWindow& window) {
    if (!isVisible) return;
    
    // Draw bullets from all our weapons first (behind player)
    for (int i = 0; i < 6; i++) {
        if (ownedWeapons[i]) {
            ownedWeapons[i]->render(window);
        }
    }
    
    if (!sprite) return;
    
    // Cool blink effect when you're invincible - like the original!
    if (isInvincible) {
        int blinkFrame = static_cast<int>(invincibilityTimer * 10) % 2;
        if (blinkFrame == 0) {
            window.draw(*sprite);
        }
    } else {
        window.draw(*sprite);
    }
}

void Player::onCollision(GameObject* other) {
    if (other == nullptr) return;
    
    std::string otherTag = other->getTag();
    
    // Enemy or enemy projectile collision
    if (otherTag == "enemy" || otherTag == "enemy_projectile") {
        if (!isInvincible && currentState != PlayerState::PARRYING) {
            takeDamage();
        }
    }
    // Pink object - can parry
    else if (otherTag == "pink_object" && currentState == PlayerState::PARRYING) {
        addCard();
        canDoubleJump = true;
    }
}

void Player::updateTimers(float deltaTime) {
    if (isInvincible) {
        invincibilityTimer -= deltaTime;
        if (invincibilityTimer <= 0) {
            isInvincible = false;
            invincibilityTimer = 0;
        }
    }
    
    if (hitTimer > 0) {
        hitTimer -= deltaTime;
        if (hitTimer <= 0) {
            hitTimer = 0;
            if (currentState == PlayerState::HIT) {
                setState(PlayerState::IDLE);
            }
        }
    }
    
    if (dashTimer > 0) {
        dashTimer -= deltaTime;
    }
}

void Player::updateMovement(float deltaTime) {
    if (currentState == PlayerState::DEAD || currentState == PlayerState::HIT) return;
    
    applyGravity(deltaTime);
    
    position.x += velocity.x * deltaTime;
    position.y += velocity.y * deltaTime;
    
    // Keep player from running off the left side of the screen
    // Right side is handled by the level (for scrolling)
    if (position.x < 0) position.x = 0;
    
    // Did we hit the ground? Time to stop falling!
    if (position.y + height >= groundLevel) {
        position.y = groundLevel - height;
        onGround = true;
        velocity.y = 0;
        isJumping = false;
        
        if (currentState == PlayerState::FALLING || currentState == PlayerState::JUMPING) {
            setState(velocity.x != 0 ? PlayerState::RUNNING : PlayerState::IDLE);
        }
    } else {
        onGround = false;
    }
}

void Player::updateCombat(float deltaTime) {
    if (currentState == PlayerState::DEAD) return;
    (void)deltaTime;
}

void Player::updateAnimation(float deltaTime) {
    animController.update(deltaTime);
}

// Movement methods
void Player::moveLeft() {
    if (currentState == PlayerState::DEAD || currentState == PlayerState::HIT) return;
    if (isLocked) return;
    
    velocity.x = -moveSpeed;
    facingRight = false;
    
    if (onGround && currentState != PlayerState::SHOOTING) {
        setState(PlayerState::RUNNING);
    }
}

void Player::moveRight() {
    if (currentState == PlayerState::DEAD || currentState == PlayerState::HIT) return;
    if (isLocked) return;
    
    velocity.x = moveSpeed;
    facingRight = true;
    
    if (onGround && currentState != PlayerState::SHOOTING) {
        setState(PlayerState::RUNNING);
    }
}

void Player::stopMoving() {
    velocity.x = 0;
    
    if (onGround && currentState == PlayerState::RUNNING) {
        setState(isShooting ? PlayerState::SHOOTING : PlayerState::IDLE);
    }
}

void Player::jump() {
    if (currentState == PlayerState::DEAD || currentState == PlayerState::HIT) return;
    
    if (onGround) {
        velocity.y = jumpStrength;
        onGround = false;
        isJumping = true;
        canDoubleJump = false;
        setState(PlayerState::JUMPING);
    } else if (canDoubleJump) {
        velocity.y = jumpStrength;
        canDoubleJump = false;
        setState(PlayerState::JUMPING);
    }
}

void Player::duck() {
    if (currentState == PlayerState::DEAD || !onGround) return;
    setState(isShooting ? PlayerState::DUCK_SHOOTING : PlayerState::DUCKING);
}

void Player::standUp() {
    if (currentState == PlayerState::DUCKING || currentState == PlayerState::DUCK_SHOOTING) {
        setState(isShooting ? PlayerState::SHOOTING : PlayerState::IDLE);
    }
}

void Player::dash() {
    if (dashTimer > 0 || currentState == PlayerState::DEAD) return;
    
    float dashSpeed = moveSpeed * 3;
    velocity.x = facingRight ? dashSpeed : -dashSpeed;
    dashTimer = dashCooldown;
    setState(PlayerState::DASHING);
    setInvincible(0.3f);
}

// Combat methods
void Player::shoot() {
    if (currentState == PlayerState::DEAD || currentState == PlayerState::HIT) return;
    
    isShooting = true;
    
    if (currentState == PlayerState::DUCKING) {
        setState(PlayerState::DUCK_SHOOTING);
    } else if (onGround && velocity.x == 0) {
        setState(PlayerState::SHOOTING);
    }
    
    // Actually fire the weapon (or start charging for Charge weapon)
    if (currentWeapon) {
        sf::Vector2f firePos(position.x + width/2, position.y + height/2);
        sf::Vector2f fireDir(facingRight ? 1.0f : -1.0f, 0.0f);
        
        // Check if it's the Charge weapon
        Charge* chargeWeapon = dynamic_cast<Charge*>(currentWeapon);
        if (chargeWeapon) {
            // Start charging if not already
            if (!chargeWeapon->isCurrentlyCharging()) {
                chargeWeapon->fire(firePos, fireDir);
            }
        } else {
            currentWeapon->fire(firePos, fireDir);
        }
    }
}

void Player::stopShooting() {
    // Release charge shot if using Charge weapon
    if (currentWeapon) {
        Charge* chargeWeapon = dynamic_cast<Charge*>(currentWeapon);
        if (chargeWeapon && chargeWeapon->isCurrentlyCharging()) {
            sf::Vector2f firePos(position.x + width/2, position.y + height/2);
            sf::Vector2f fireDir(facingRight ? 1.0f : -1.0f, 0.0f);
            chargeWeapon->releaseCharge(firePos, fireDir);
        }
    }
    
    isShooting = false;
    
    if (currentState == PlayerState::SHOOTING) {
        setState(PlayerState::IDLE);
    } else if (currentState == PlayerState::DUCK_SHOOTING) {
        setState(PlayerState::DUCKING);
    }
}

void Player::toggleLock() {
    isLocked = !isLocked;
    if (isLocked) {
        velocity.x = 0;
    }
}

void Player::parry() {
    if (!canParry || !isJumping || currentState == PlayerState::DEAD) return;
    setState(PlayerState::PARRYING);
    canParry = false;
}

void Player::aim(AimDirection direction) {
    aimDirection = direction;
}

void Player::executeEXMove() {
    if (useCards(1)) {
        // Weapon handles EX move execution
    }
}

// State management
void Player::setState(PlayerState newState) {
    if (newState == currentState) return;
    
    previousState = currentState;
    currentState = newState;
    
    switch (currentState) {
        case PlayerState::IDLE:
            animController.playAnimation("idle");
            break;
        case PlayerState::RUNNING:
            animController.playAnimation("run");
            break;
        case PlayerState::JUMPING:
            animController.playAnimation("jump");
            break;
        case PlayerState::FALLING:
            animController.playAnimation("fall");
            break;
        case PlayerState::SHOOTING:
            animController.playAnimation("shoot");
            break;
        case PlayerState::DUCKING:
            animController.playAnimation("duck");
            break;
        case PlayerState::HIT:
            animController.playAnimation("hit");
            break;
        case PlayerState::DEAD:
            animController.playAnimation("death");
            break;
        default:
            break;
    }
}

// Health and lives
void Player::takeDamage(int damage) {
    if (isInvincible || currentState == PlayerState::DEAD) return;
    
    health -= damage;
    hitTimer = 0.5f;
    setState(PlayerState::HIT);
    setInvincible(invincibilityDuration);
    
    if (health <= 0) {
        lives--;
        if (lives > 0) {
            health = maxHealth;
            respawn();
        } else {
            die();
        }
    }
}

void Player::heal(int amount) {
    health += amount;
    if (health > maxHealth) health = maxHealth;
}

void Player::die() {
    setState(PlayerState::DEAD);
    velocity = sf::Vector2f(0, 0);
}

void Player::respawn() {
    health = maxHealth;
    setState(PlayerState::IDLE);
    setInvincible(3.0f);
}

void Player::addLife() {
    lives++;
    if (lives > maxLives) lives = maxLives;
}

// Super meter
void Player::addCard(int amount) {
    superMeter += amount;
    if (superMeter > maxCards) superMeter = maxCards;
}

bool Player::useCards(int amount) {
    if (superMeter >= amount) {
        superMeter -= amount;
        return true;
    }
    return false;
}

// Weapon management
void Player::setWeapon(Weapon* weapon, int slot) {
    if (slot == 0) {
        currentWeapon = weapon;
    } else {
        secondaryWeapon = weapon;
    }
}

void Player::switchWeapon() {
    // Switch between primary and secondary weapon slots
    activeWeaponSlot = (activeWeaponSlot == 0) ? 1 : 0;
    if (activeWeaponSlot == 0) {
        currentWeapon = ownedWeapons[primaryWeaponIndex];
    } else {
        currentWeapon = ownedWeapons[secondaryWeaponIndex];
    }
    std::cout << "Switched to " << (currentWeapon ? currentWeapon->getName() : "no weapon") << std::endl;
}

void Player::selectWeapon(int index) {
    // Select weapon by number key (1-6)
    if (index < 1 || index > 6) return;
    int weaponIdx = index - 1;
    
    if (ownedWeapons[weaponIdx]) {
        // Set as primary weapon
        primaryWeaponIndex = weaponIdx;
        currentWeapon = ownedWeapons[weaponIdx];
        activeWeaponSlot = 0;
        std::cout << "Selected: " << currentWeapon->getName() << std::endl;
    }
}

std::string Player::getWeaponName(int index) const {
    if (index < 0 || index >= 6 || !ownedWeapons[index]) return "None";
    return ownedWeapons[index]->getName();
}

// Physics
void Player::applyGravity(float deltaTime) {
    (void)deltaTime;
    if (!onGround) {
        velocity.y += gravity;
        if (velocity.y >= terminalVelocity) {
            velocity.y = terminalVelocity;
        }
        
        if (velocity.y > 0 && currentState == PlayerState::JUMPING) {
            setState(PlayerState::FALLING);
        }
    }
}

void Player::setInvincible(float duration) {
    isInvincible = true;
    invincibilityTimer = duration;
}

void Player::setupAnimations() {
    // Animation setup - only if sprite exists
    if (sprite) {
        animController.setTargetSprite(&(*sprite));
    }
}

// --- Cuphead: The Red Cup Brother! ---
// His super art gives all weapons MEGA DAMAGE for 10 seconds!

Cuphead::Cuphead() 
    : Player(), megaDamageActive(false), megaDamageDuration(10.0f),
      megaDamageTimer(0.f), damageMultiplier(2.0f) {
    characterName = "Cuphead";
    // Load Cuphead texture
    if (!loadTexture("Data/Cuphead.png")) {
        std::cout << "Warning: Could not load Cuphead.png" << std::endl;
    }
    
    // Create all 6 weapons
    ownedWeapons[0] = new Peashooter();
    ownedWeapons[1] = new Spread();
    ownedWeapons[2] = new Chaser();
    ownedWeapons[3] = new Lobber();
    ownedWeapons[4] = new Charge();
    ownedWeapons[5] = new Roundabout();
    
    // Set owner for all weapons
    for (int i = 0; i < 6; i++) {
        if (ownedWeapons[i]) {
            ownedWeapons[i]->setOwner(this);
        }
    }
    
    // Cuphead starts with Peashooter (reliable) and Spread (powerful)
    primaryWeaponIndex = 0;
    secondaryWeaponIndex = 1;
    currentWeapon = ownedWeapons[0];
    secondaryWeapon = ownedWeapons[1];
}

Cuphead::Cuphead(float x, float y) 
    : Player(x, y), megaDamageActive(false), megaDamageDuration(10.0f),
      megaDamageTimer(0.f), damageMultiplier(2.0f) {
    characterName = "Cuphead";
    // Load Cuphead texture
    if (!loadTexture("Data/Cuphead.png")) {
        std::cout << "Warning: Could not load Cuphead.png" << std::endl;
    }
    
    // Create all 6 weapons
    ownedWeapons[0] = new Peashooter();
    ownedWeapons[1] = new Spread();
    ownedWeapons[2] = new Chaser();
    ownedWeapons[3] = new Lobber();
    ownedWeapons[4] = new Charge();
    ownedWeapons[5] = new Roundabout();
    
    // Set owner for all weapons
    for (int i = 0; i < 6; i++) {
        if (ownedWeapons[i]) {
            ownedWeapons[i]->setOwner(this);
        }
    }
    
    // Set default weapons
    primaryWeaponIndex = 0;  // Peashooter
    secondaryWeaponIndex = 1;  // Spread
    currentWeapon = ownedWeapons[0];
    secondaryWeapon = ownedWeapons[1];
}

Cuphead::~Cuphead() {
}

void Cuphead::update(float deltaTime) {
    Player::update(deltaTime);
    updateSuperArt(deltaTime);
}

void Cuphead::activateSuperArt() {
    if (hasFullMeter()) {
        useCards(5);
        megaDamageActive = true;
        megaDamageTimer = megaDamageDuration;
        setState(PlayerState::SUPER_ART);
        std::cout << "Cuphead: MEGA DAMAGE ACTIVATED!" << std::endl;
    }
}

void Cuphead::updateSuperArt(float deltaTime) {
    if (megaDamageActive) {
        megaDamageTimer -= deltaTime;
        if (megaDamageTimer <= 0) {
            megaDamageActive = false;
            megaDamageTimer = 0;
            std::cout << "Cuphead: Mega Damage ended." << std::endl;
        }
    }
}

// --- Mugman: The Blue Cup Brother! ---
// His super art makes him INVINCIBLE for 5 seconds!

Mugman::Mugman() 
    : Player(), superInvincibilityActive(false), superInvincibilityDuration(5.0f),
      superInvincibilityTimer(0.f) {
    characterName = "Mugman";
    // Load Mugman texture
    if (!loadTexture("Data/Mugman.png")) {
        std::cout << "Warning: Could not load Mugman.png" << std::endl;
    }
    
    // Create all 6 weapons
    ownedWeapons[0] = new Peashooter();
    ownedWeapons[1] = new Spread();
    ownedWeapons[2] = new Chaser();
    ownedWeapons[3] = new Lobber();
    ownedWeapons[4] = new Charge();
    ownedWeapons[5] = new Roundabout();
    
    // Set owner for all weapons
    for (int i = 0; i < 6; i++) {
        if (ownedWeapons[i]) {
            ownedWeapons[i]->setOwner(this);
        }
    }
    
    // Mugman prefers Peashooter (safe) and Chaser (easy aiming)
    primaryWeaponIndex = 0;
    secondaryWeaponIndex = 2;
    currentWeapon = ownedWeapons[0];
    secondaryWeapon = ownedWeapons[2];
}

Mugman::Mugman(float x, float y) 
    : Player(x, y), superInvincibilityActive(false), superInvincibilityDuration(5.0f),
      superInvincibilityTimer(0.f) {
    characterName = "Mugman";
    // Load Mugman texture
    if (!loadTexture("Data/Mugman.png")) {
        std::cout << "Warning: Could not load Mugman.png" << std::endl;
    }
    
    // Create all 6 weapons
    ownedWeapons[0] = new Peashooter();
    ownedWeapons[1] = new Spread();
    ownedWeapons[2] = new Chaser();
    ownedWeapons[3] = new Lobber();
    ownedWeapons[4] = new Charge();
    ownedWeapons[5] = new Roundabout();
    
    // Set owner for all weapons
    for (int i = 0; i < 6; i++) {
        if (ownedWeapons[i]) {
            ownedWeapons[i]->setOwner(this);
        }
    }
    
    // Set default weapons
    primaryWeaponIndex = 0;  // Peashooter
    secondaryWeaponIndex = 2;  // Chaser
    currentWeapon = ownedWeapons[0];
    secondaryWeapon = ownedWeapons[2];
}

Mugman::~Mugman() {
}

void Mugman::update(float deltaTime) {
    Player::update(deltaTime);
    updateSuperArt(deltaTime);
}

void Mugman::activateSuperArt() {
    if (hasFullMeter()) {
        useCards(5);
        superInvincibilityActive = true;
        superInvincibilityTimer = superInvincibilityDuration;
        setInvincible(superInvincibilityDuration);
        setState(PlayerState::SUPER_ART);
        std::cout << "Mugman: INVINCIBILITY ACTIVATED!" << std::endl;
    }
}

void Mugman::updateSuperArt(float deltaTime) {
    if (superInvincibilityActive) {
        superInvincibilityTimer -= deltaTime;
        if (superInvincibilityTimer <= 0) {
            superInvincibilityActive = false;
            superInvincibilityTimer = 0;
            std::cout << "Mugman: Invincibility ended." << std::endl;
        }
    }
}
