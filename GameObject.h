/*
 * Cuphead Clone - OOP Final Project
 * GameObject.h - Base class for all game objects (SFML 3)
 * 
 * This is the fundamental base class demonstrating OOP principles.
 * All game entities inherit from this class (Inheritance).
 */

#ifndef GAMEOBJECT_H
#define GAMEOBJECT_H

#include <SFML/Graphics.hpp>
#include <string>
#include <optional>

class GameObject {
protected:
    sf::Vector2f position;
    sf::Vector2f velocity;
    std::optional<sf::Sprite> sprite;  // SFML 3: Use optional since Sprite needs texture
    sf::Texture texture;
    
    float width;
    float height;
    bool isActive;
    bool isVisible;
    
    std::string tag; // Used for identification (e.g., "player", "enemy", "projectile")
    
public:
    GameObject();
    GameObject(float x, float y);
    virtual ~GameObject();
    
    // Pure virtual methods (Abstraction) - must be implemented by derived classes
    virtual void update(float deltaTime) = 0;
    virtual void render(sf::RenderWindow& window) = 0;
    
    // Virtual methods that can be overridden (Polymorphism)
    virtual void onCollision(GameObject* other);
    virtual sf::FloatRect getBounds() const;
    virtual bool checkCollision(const GameObject& other) const;
    
    // Position and movement
    void setPosition(float x, float y);
    void setPosition(const sf::Vector2f& pos);
    sf::Vector2f getPosition() const { return position; }
    
    void setVelocity(float vx, float vy);
    void setVelocity(const sf::Vector2f& vel);
    sf::Vector2f getVelocity() const { return velocity; }
    
    void move(float dx, float dy);
    void move(const sf::Vector2f& offset);
    
    // State management
    void setActive(bool active) { isActive = active; }
    bool getActive() const { return isActive; }
    
    void setVisible(bool visible) { isVisible = visible; }
    bool getVisible() const { return isVisible; }
    
    // Texture and sprite
    bool loadTexture(const std::string& filename);
    void setScale(float scaleX, float scaleY);
    void setTextureRect(const sf::IntRect& rect);
    sf::Sprite* getSprite() { return sprite ? &(*sprite) : nullptr; }
    bool hasSprite() const { return sprite.has_value(); }
    
    // Tag system
    void setTag(const std::string& t) { tag = t; }
    std::string getTag() const { return tag; }
    
    // Dimensions
    float getWidth() const { return width; }
    float getHeight() const { return height; }
    void setDimensions(float w, float h) { width = w; height = h; }
};

#endif // GAMEOBJECT_H
