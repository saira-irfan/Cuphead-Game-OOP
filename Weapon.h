/*
 * Cuphead Clone - OOP Final Project
 * Weapon.h - Weapon system with different weapon types (SFML 3)
 */

#ifndef WEAPON_H
#define WEAPON_H

#include "GameObject.h"
#include <vector>
#include <memory>

// Forward declaration
class Player;

// Projectile types
enum class ProjectileType {
    PEASHOOTER,
    SPREAD,
    CHASER,
    LOBBER,
    CHARGE,
    ROUNDABOUT,
    EX_BLAST
};

/*
 * Projectile - Base class for all weapon projectiles
 */
class Projectile : public GameObject {
protected:
    int damage;
    float speed;
    float lifetime;
    float elapsedTime;
    
    ProjectileType type;
    sf::Vector2f direction;
    
    bool isPink;
    bool isEXShot;
    
    Player* owner;
    
public:
    Projectile();
    Projectile(float x, float y, const sf::Vector2f& dir, int dmg, float spd);
    virtual ~Projectile();
    
    virtual void update(float deltaTime) override;
    virtual void render(sf::RenderWindow& window) override;
    virtual void onCollision(GameObject* other) override;
    
    virtual void onHit(GameObject* target);
    virtual void onExpire();
    
    int getDamage() const { return damage; }
    void setDamage(int dmg) { damage = dmg; }
    void setOwner(Player* p) { owner = p; }
    bool isEX() const { return isEXShot; }
    void setEX(bool ex) { isEXShot = ex; }
    ProjectileType getType() const { return type; }
};

/*
 * Weapon - Abstract base class for all weapons
 */
class Weapon {
protected:
    std::string name;
    int baseDamage;
    float fireRate;
    float timeSinceLastShot;
    
    sf::Texture projectileTexture;
    // Note: SFML 3 Sound has no default constructor - removed from base
    
    Player* owner;
    
    std::vector<std::unique_ptr<Projectile>> activeProjectiles;
    
    bool isAutomatic;
    
public:
    Weapon();
    Weapon(const std::string& weaponName, int damage, float rate);
    virtual ~Weapon();
    
    virtual void fire(const sf::Vector2f& position, const sf::Vector2f& direction) = 0;
    virtual void executeEXMove(const sf::Vector2f& position, const sf::Vector2f& direction) = 0;
    
    virtual void update(float deltaTime);
    virtual void render(sf::RenderWindow& window);
    
    bool canFire() const { return timeSinceLastShot >= (1.0f / fireRate); }
    void resetFireTimer() { timeSinceLastShot = 0; }
    
    void updateProjectiles(float deltaTime);
    void renderProjectiles(sf::RenderWindow& window);
    void clearProjectiles();
    std::vector<std::unique_ptr<Projectile>>& getProjectiles() { return activeProjectiles; }
    
    std::string getName() const { return name; }
    int getBaseDamage() const { return baseDamage; }
    void setOwner(Player* p) { owner = p; }
    bool isWeaponAutomatic() const { return isAutomatic; }
};

/*
 * Peashooter - Default weapon, balanced stats
 */
class Peashooter : public Weapon {
private:
    class PeashooterProjectile : public Projectile {
    public:
        PeashooterProjectile(float x, float y, const sf::Vector2f& dir, int dmg);
        virtual void update(float deltaTime) override;
    };
    
public:
    Peashooter();
    virtual ~Peashooter();
    
    virtual void fire(const sf::Vector2f& position, const sf::Vector2f& direction) override;
    virtual void executeEXMove(const sf::Vector2f& position, const sf::Vector2f& direction) override;
};

/*
 * Spread - Shotgun-like, high DPS at close range
 */
class Spread : public Weapon {
private:
    int projectilesPerShot;
    float spreadAngle;
    
    class SpreadProjectile : public Projectile {
    public:
        SpreadProjectile(float x, float y, const sf::Vector2f& dir, int dmg);
        virtual void update(float deltaTime) override;
    };
    
public:
    Spread();
    virtual ~Spread();
    
    virtual void fire(const sf::Vector2f& position, const sf::Vector2f& direction) override;
    virtual void executeEXMove(const sf::Vector2f& position, const sf::Vector2f& direction) override;
};

/*
 * Chaser - Auto-aiming, low damage
 */
class Chaser : public Weapon {
private:
    class ChaserProjectile : public Projectile {
    private:
        GameObject* target;
        float turnSpeed;
        
    public:
        ChaserProjectile(float x, float y, int dmg);
        virtual void update(float deltaTime) override;
        void setTarget(GameObject* t) { target = t; }
    };
    
public:
    Chaser();
    virtual ~Chaser();
    
    virtual void fire(const sf::Vector2f& position, const sf::Vector2f& direction) override;
    virtual void executeEXMove(const sf::Vector2f& position, const sf::Vector2f& direction) override;
    
    void setTargetList(std::vector<GameObject*>* enemies);
    
private:
    std::vector<GameObject*>* enemyList;
};

/*
 * Lobber - Arc projectiles, high damage
 */
class Lobber : public Weapon {
private:
    class LobberProjectile : public Projectile {
    private:
        float gravity;
        int bounceCount;
        int maxBounces;
        
    public:
        LobberProjectile(float x, float y, const sf::Vector2f& dir, int dmg);
        virtual void update(float deltaTime) override;
        void bounce(float groundY);
    };
    
public:
    Lobber();
    virtual ~Lobber();
    
    virtual void fire(const sf::Vector2f& position, const sf::Vector2f& direction) override;
    virtual void executeEXMove(const sf::Vector2f& position, const sf::Vector2f& direction) override;
};

/*
 * Charge - Hold to charge, release for massive damage
 */
class Charge : public Weapon {
private:
    float chargeTime;
    float maxChargeTime;
    bool isCharging;
    
    class ChargeProjectile : public Projectile {
    private:
        float chargeLevel;
        
    public:
        ChargeProjectile(float x, float y, const sf::Vector2f& dir, int dmg, float charge);
        virtual void update(float deltaTime) override;
    };
    
public:
    Charge();
    virtual ~Charge();
    
    virtual void update(float deltaTime) override;  // Override to update charging
    virtual void fire(const sf::Vector2f& position, const sf::Vector2f& direction) override;
    virtual void executeEXMove(const sf::Vector2f& position, const sf::Vector2f& direction) override;
    
    void startCharging();
    void releaseCharge(const sf::Vector2f& position, const sf::Vector2f& direction);
    float getChargePercentage() const { return chargeTime / maxChargeTime; }
    bool isFullyCharged() const { return chargeTime >= maxChargeTime; }
    bool isCurrentlyCharging() const { return isCharging; }
    void updateCharge(float deltaTime);
};

/*
 * Roundabout - Boomerang-like, returns after traveling forward
 */
class Roundabout : public Weapon {
private:
    class RoundaboutProjectile : public Projectile {
    private:
        float travelDistance;
        float maxForwardDistance;
        bool isReturning;
        sf::Vector2f startPosition;
        
    public:
        RoundaboutProjectile(float x, float y, const sf::Vector2f& dir, int dmg);
        virtual void update(float deltaTime) override;
    };
    
public:
    Roundabout();
    virtual ~Roundabout();
    
    virtual void fire(const sf::Vector2f& position, const sf::Vector2f& direction) override;
    virtual void executeEXMove(const sf::Vector2f& position, const sf::Vector2f& direction) override;
};

#endif // WEAPON_H
