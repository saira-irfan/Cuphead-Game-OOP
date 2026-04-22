// Projectile.h - Projectile System
// OOP Principles: Inheritance, Polymorphism

#ifndef PROJECTILE_H
#define PROJECTILE_H

#include "GameObject.h"
#include <cmath>

// Forward declaration
class Player;
class Enemy;

// Base Projectile class
class Projectile : public GameObject {
protected:
    float damage;
    float speed;
    float lifetime;
    float maxLifetime;
    bool parryable;
    bool piercing;
    int pierceCount;
    int maxPierces;
    
    sf::Vector2f direction;

public:
    Projectile() : damage(1.0f), speed(500.0f), lifetime(0.0f), 
                   maxLifetime(5.0f), parryable(false), piercing(false),
                   pierceCount(0), maxPierces(1) {}
    virtual ~Projectile() {}
    
    virtual void initialize(float x, float y, float dirX, float dirY) {
        position = sf::Vector2f(x, y);
        direction = sf::Vector2f(dirX, dirY);
        
        // Normalize direction
        float length = std::sqrt(dirX * dirX + dirY * dirY);
        if (length > 0) {
            direction.x /= length;
            direction.y /= length;
        }
        
        velocity = direction * speed;
        active = true;
        lifetime = 0.0f;
        pierceCount = 0;
    }
    
    virtual void update(float deltaTime) override {
        if (!active) return;
        
        // Update position
        position += velocity * deltaTime;
        sprite.setPosition(position);
        
        // Update lifetime
        lifetime += deltaTime;
        if (lifetime >= maxLifetime) {
            deactivate();
        }
        
        // Check screen bounds
        if (position.x < -100 || position.x > 1236 ||
            position.y < -100 || position.y > 996) {
            deactivate();
        }
        
        // Update animation
        if (animation) {
            animation->update(deltaTime);
            sprite.setTextureRect(animation->getCurrentFrame());
        }
    }
    
    void onHit() {
        if (piercing) {
            pierceCount++;
            if (pierceCount >= maxPierces) {
                deactivate();
            }
        } else {
            deactivate();
        }
    }
    
    // Getters
    float getDamage() const { return damage; }
    float getSpeed() const { return speed; }
    bool isParryable() const { return parryable; }
    bool isPiercing() const { return piercing; }
    
    // Setters
    void setDamage(float d) { damage = d; }
    void setSpeed(float s) { 
        speed = s;
        velocity = direction * speed;
    }
    void setParryable(bool p) { parryable = p; }
    void setPiercing(bool p) { piercing = p; }
    void setMaxPierces(int m) { maxPierces = m; }
    void setMaxLifetime(float l) { maxLifetime = l; }
};

// Peashooter projectile - simple straight shot
class PeashooterProjectile : public Projectile {
public:
    PeashooterProjectile() {
        damage = 4.0f;
        speed = 600.0f;
        maxLifetime = 3.0f;
    }
    
    bool initialize() {
        if (!texture.loadFromFile("Data/projectile_pea.png")) {
            return false;
        }
        sprite.setTexture(texture);
        sprite.setScale(0.5f, 0.5f);
        
        sf::Vector2u size = texture.getSize();
        sprite.setOrigin(size.x / 2.0f, size.y / 2.0f);
        
        return true;
    }
};

// Spread projectile - fans out
class SpreadProjectile : public Projectile {
public:
    SpreadProjectile() {
        damage = 2.0f;
        speed = 500.0f;
        maxLifetime = 0.5f; // Short range
    }
    
    bool initialize() {
        if (!texture.loadFromFile("Data/projectile_spread.png")) {
            return false;
        }
        sprite.setTexture(texture);
        sprite.setScale(0.4f, 0.4f);
        
        return true;
    }
};

// Chaser projectile - homes in on enemies
class ChaserProjectile : public Projectile {
private:
    float homingStrength;
    Enemy* target;

public:
    ChaserProjectile() : homingStrength(5.0f), target(nullptr) {
        damage = 3.0f;
        speed = 400.0f;
        maxLifetime = 4.0f;
    }
    
    bool initialize() {
        if (!texture.loadFromFile("Data/projectile_chaser.png")) {
            return false;
        }
        sprite.setTexture(texture);
        sprite.setScale(0.5f, 0.5f);
        
        return true;
    }
    
    void setTarget(Enemy* t) {
        target = t;
    }
    
    void update(float deltaTime) override {
        if (!active) return;
        
        // Home towards target
        if (target && target->isActive()) {
            sf::Vector2f targetPos = target->getPosition();
            sf::Vector2f toTarget = targetPos - position;
            
            float length = std::sqrt(toTarget.x * toTarget.x + toTarget.y * toTarget.y);
            if (length > 0) {
                toTarget.x /= length;
                toTarget.y /= length;
                
                // Gradually turn towards target
                direction.x += (toTarget.x - direction.x) * homingStrength * deltaTime;
                direction.y += (toTarget.y - direction.y) * homingStrength * deltaTime;
                
                // Normalize
                length = std::sqrt(direction.x * direction.x + direction.y * direction.y);
                if (length > 0) {
                    direction.x /= length;
                    direction.y /= length;
                }
                
                velocity = direction * speed;
            }
        }
        
        Projectile::update(deltaTime);
    }
};

// Lobber projectile - arcs like a grenade
class LobberProjectile : public Projectile {
private:
    float gravity;
    float bounceCount;
    int maxBounces;

public:
    LobberProjectile() : gravity(800.0f), bounceCount(0), maxBounces(1) {
        damage = 8.0f;
        speed = 350.0f;
        maxLifetime = 5.0f;
    }
    
    bool initialize() {
        if (!texture.loadFromFile("Data/projectile_lobber.png")) {
            return false;
        }
        sprite.setTexture(texture);
        sprite.setScale(0.6f, 0.6f);
        
        return true;
    }
    
    void initialize(float x, float y, float dirX, float dirY) override {
        Projectile::initialize(x, y, dirX, dirY);
        // Add initial upward velocity for arc
        velocity.y = -300.0f;
        bounceCount = 0;
    }
    
    void update(float deltaTime) override {
        if (!active) return;
        
        // Apply gravity
        velocity.y += gravity * deltaTime;
        
        // Update position
        position += velocity * deltaTime;
        sprite.setPosition(position);
        
        // Bounce off ground
        if (position.y > 750.0f) { // Ground level
            position.y = 750.0f;
            bounceCount++;
            
            if (bounceCount >= maxBounces) {
                // Explode on final bounce
                deactivate();
            } else {
                velocity.y = -velocity.y * 0.6f; // Damped bounce
            }
        }
        
        // Update lifetime
        lifetime += deltaTime;
        if (lifetime >= maxLifetime) {
            deactivate();
        }
        
        // Update animation
        if (animation) {
            animation->update(deltaTime);
            sprite.setTextureRect(animation->getCurrentFrame());
        }
    }
};

// Charge projectile - grows more powerful when charged
class ChargeProjectile : public Projectile {
private:
    float chargeLevel; // 0.0 to 1.0
    bool fullyCharged;

public:
    ChargeProjectile() : chargeLevel(0.0f), fullyCharged(false) {
        damage = 4.0f; // Base damage
        speed = 500.0f;
        maxLifetime = 3.0f;
    }
    
    bool initialize() {
        if (!texture.loadFromFile("Data/projectile_charge.png")) {
            return false;
        }
        sprite.setTexture(texture);
        sprite.setScale(0.5f, 0.5f);
        
        return true;
    }
    
    void setChargeLevel(float charge) {
        chargeLevel = charge;
        fullyCharged = (charge >= 1.0f);
        
        // Scale damage and size based on charge
        if (fullyCharged) {
            damage = 40.0f; // Full charge massive damage
            sprite.setScale(1.2f, 1.2f);
            piercing = true;
            maxPierces = 3;
        } else {
            damage = 4.0f + chargeLevel * 20.0f;
            float scale = 0.5f + chargeLevel * 0.5f;
            sprite.setScale(scale, scale);
        }
    }
    
    bool isFullyCharged() const { return fullyCharged; }
};

// Roundabout projectile - boomerang behavior
class RoundaboutProjectile : public Projectile {
private:
    float returnTime;
    bool returning;
    sf::Vector2f startPosition;

public:
    RoundaboutProjectile() : returnTime(0.0f), returning(false) {
        damage = 5.0f;
        speed = 400.0f;
        maxLifetime = 6.0f;
    }
    
    bool initialize() {
        if (!texture.loadFromFile("Data/projectile_roundabout.png")) {
            return false;
        }
        sprite.setTexture(texture);
        sprite.setScale(0.5f, 0.5f);
        
        return true;
    }
    
    void initialize(float x, float y, float dirX, float dirY) override {
        Projectile::initialize(x, y, dirX, dirY);
        startPosition = sf::Vector2f(x, y);
        returning = false;
        returnTime = 0.0f;
    }
    
    void update(float deltaTime) override {
        if (!active) return;
        
        returnTime += deltaTime;
        
        // After 0.5 seconds, start returning
        if (!returning && returnTime >= 0.5f) {
            returning = true;
            direction = -direction;
            velocity = direction * speed;
        }
        
        // Update position
        position += velocity * deltaTime;
        sprite.setPosition(position);
        
        // Rotate sprite
        float rotation = sprite.getRotation();
        sprite.setRotation(rotation + 720.0f * deltaTime);
        
        // Update lifetime
        lifetime += deltaTime;
        if (lifetime >= maxLifetime) {
            deactivate();
        }
        
        // Update animation
        if (animation) {
            animation->update(deltaTime);
            sprite.setTextureRect(animation->getCurrentFrame());
        }
    }
    
    bool isReturning() const { return returning; }
};

// Enemy projectiles
class EnemyProjectile : public Projectile {
public:
    EnemyProjectile() {
        damage = 1.0f;
        speed = 300.0f;
        maxLifetime = 5.0f;
    }
    
    bool initialize() {
        if (!texture.loadFromFile("Data/projectile_enemy.png")) {
            return false;
        }
        sprite.setTexture(texture);
        sprite.setScale(0.5f, 0.5f);
        
        return true;
    }
};

// Parryable projectile (pink)
class ParryableProjectile : public Projectile {
public:
    ParryableProjectile() {
        damage = 1.0f;
        speed = 250.0f;
        maxLifetime = 5.0f;
        parryable = true;
    }
    
    bool initialize() {
        if (!texture.loadFromFile("Data/projectile_parry.png")) {
            return false;
        }
        sprite.setTexture(texture);
        sprite.setScale(0.5f, 0.5f);
        
        return true;
    }
};

// Boss projectiles
class TridentLaser : public Projectile {
public:
    TridentLaser() {
        damage = 2.0f;
        speed = 600.0f;
        maxLifetime = 3.0f;
    }
    
    bool initialize() {
        if (!texture.loadFromFile("Data/projectile_trident.png")) {
            return false;
        }
        sprite.setTexture(texture);
        sprite.setScale(0.8f, 0.3f);
        
        return true;
    }
};

class GargoyleFireball : public Projectile {
public:
    GargoyleFireball() {
        damage = 1.0f;
        speed = 350.0f;
        maxLifetime = 4.0f;
    }
    
    bool initialize() {
        if (!texture.loadFromFile("Data/projectile_fireball.png")) {
            return false;
        }
        sprite.setTexture(texture);
        sprite.setScale(0.6f, 0.6f);
        
        return true;
    }
};

// Object pool for projectiles
template<typename T>
class ProjectilePool {
private:
    std::vector<std::unique_ptr<T>> pool;
    int poolSize;
    int nextIndex;

public:
    ProjectilePool(int size = 50) : poolSize(size), nextIndex(0) {
        pool.resize(poolSize);
        for (int i = 0; i < poolSize; i++) {
            pool[i] = std::make_unique<T>();
            pool[i]->initialize();
            pool[i]->deactivate();
        }
    }
    
    T* acquire() {
        // Find inactive projectile
        for (int i = 0; i < poolSize; i++) {
            int idx = (nextIndex + i) % poolSize;
            if (!pool[idx]->isActive()) {
                nextIndex = (idx + 1) % poolSize;
                return pool[idx].get();
            }
        }
        
        // All in use, reuse oldest
        T* projectile = pool[nextIndex].get();
        nextIndex = (nextIndex + 1) % poolSize;
        return projectile;
    }
    
    void updateAll(float deltaTime) {
        for (auto& projectile : pool) {
            if (projectile->isActive()) {
                projectile->update(deltaTime);
            }
        }
    }
    
    void renderAll(sf::RenderWindow& window) {
        for (auto& projectile : pool) {
            if (projectile->isActive()) {
                projectile->render(window);
            }
        }
    }
    
    std::vector<T*> getActiveProjectiles() {
        std::vector<T*> active;
        for (auto& projectile : pool) {
            if (projectile->isActive()) {
                active.push_back(projectile.get());
            }
        }
        return active;
    }
    
    void deactivateAll() {
        for (auto& projectile : pool) {
            projectile->deactivate();
        }
    }
};

#endif // PROJECTILE_H
