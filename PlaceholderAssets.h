// PlaceholderAssets.h - Generates placeholder textures when assets are missing (SFML 3)
// Use this for testing without actual game assets

#ifndef PLACEHOLDERASSETS_H
#define PLACEHOLDERASSETS_H

#include "SFML/Graphics.hpp"
#include <map>
#include <string>
#include <cstdint>

class PlaceholderAssets {
private:
    inline static std::map<std::string, sf::Texture> textures;
    inline static bool initialized = false;
    
    // SFML 3: Image::resize instead of create, setPixel takes Vector2u
    static sf::Texture createColoredTexture(int width, int height, 
                                            sf::Color color, sf::Color outline = sf::Color::Black) {
        sf::Image image({static_cast<unsigned int>(width), static_cast<unsigned int>(height)}, color);
        
        // Add outline
        for (unsigned int x = 0; x < static_cast<unsigned int>(width); x++) {
            image.setPixel({x, 0}, outline);
            image.setPixel({x, static_cast<unsigned int>(height - 1)}, outline);
        }
        for (unsigned int y = 0; y < static_cast<unsigned int>(height); y++) {
            image.setPixel({0, y}, outline);
            image.setPixel({static_cast<unsigned int>(width - 1), y}, outline);
        }
        
        sf::Texture texture;
        (void)texture.loadFromImage(image);
        return texture;
    }
    
    // Create a simple spritesheet (horizontal strip)
    static sf::Texture createSpritesheetTexture(int frameWidth, int frameHeight, 
                                                 int frameCount, sf::Color color) {
        sf::Image image({static_cast<unsigned int>(frameWidth * frameCount), 
                        static_cast<unsigned int>(frameHeight)}, color);
        
        // Add frame separators
        for (int i = 0; i < frameCount; i++) {
            unsigned int x = static_cast<unsigned int>(i * frameWidth);
            for (unsigned int y = 0; y < static_cast<unsigned int>(frameHeight); y++) {
                image.setPixel({x, y}, sf::Color::Black);
                image.setPixel({x + static_cast<unsigned int>(frameWidth - 1), y}, sf::Color::Black);
            }
            // Add frame number indicator (simple dots)
            for (int d = 0; d <= i && d < 5; d++) {
                image.setPixel({x + 5 + static_cast<unsigned int>(d * 3), 5}, sf::Color::White);
            }
        }
        
        sf::Texture texture;
        (void)texture.loadFromImage(image);
        return texture;
    }
    
    // Create circular texture for projectiles
    static sf::Texture createCircleTexture(int radius, sf::Color color) {
        unsigned int size = static_cast<unsigned int>(radius * 2);
        sf::Image image({size, size}, sf::Color::Transparent);
        
        int cx = radius, cy = radius;
        for (unsigned int y = 0; y < size; y++) {
            for (unsigned int x = 0; x < size; x++) {
                int dx = static_cast<int>(x) - cx;
                int dy = static_cast<int>(y) - cy;
                if (dx * dx + dy * dy <= radius * radius) {
                    image.setPixel({x, y}, color);
                }
            }
        }
        
        sf::Texture texture;
        (void)texture.loadFromImage(image);
        return texture;
    }
    
    // Create heart shape for health
    static sf::Texture createHeartTexture(int size, sf::Color color) {
        sf::Image image({static_cast<unsigned int>(size), static_cast<unsigned int>(size)}, 
                       sf::Color::Transparent);
        
        int r = size / 4;
        int cx1 = size / 3;
        int cx2 = 2 * size / 3;
        int cy = size / 3;
        
        for (unsigned int y = 0; y < static_cast<unsigned int>(size); y++) {
            for (unsigned int x = 0; x < static_cast<unsigned int>(size); x++) {
                int dx1 = static_cast<int>(x) - cx1, dy1 = static_cast<int>(y) - cy;
                int dx2 = static_cast<int>(x) - cx2, dy2 = static_cast<int>(y) - cy;
                bool inTriangle = (static_cast<int>(y) > cy) && 
                                  (static_cast<int>(x) >= size / 2 - (static_cast<int>(y) - cy)) && 
                                  (static_cast<int>(x) <= size / 2 + (static_cast<int>(y) - cy));
                
                if (dx1 * dx1 + dy1 * dy1 <= r * r ||
                    dx2 * dx2 + dy2 * dy2 <= r * r ||
                    inTriangle) {
                    image.setPixel({x, y}, color);
                }
            }
        }
        
        sf::Texture texture;
        (void)texture.loadFromImage(image);
        return texture;
    }

public:
    // Try to load texture from file, fall back to generated placeholder
    static bool tryLoadTexture(const std::string& name, const std::string& filepath,
                               int fallbackWidth, int fallbackHeight, sf::Color fallbackColor) {
        sf::Texture tex;
        if (tex.loadFromFile(filepath)) {
            textures[name] = std::move(tex);
            return true;
        }
        // Fallback to generated placeholder
        textures[name] = createSpritesheetTexture(fallbackWidth, fallbackHeight, 1, fallbackColor);
        return false;
    }
    
    static void initialize() {
        if (initialized) return;
        
        // Player textures - try real files first
        tryLoadTexture("cuphead_idle", "Data/Cuphead.png", 64, 64, sf::Color(50, 50, 200));
        tryLoadTexture("cuphead_run", "Data/Cuphead.png", 64, 64, sf::Color(50, 50, 200));
        tryLoadTexture("cuphead_jump", "Data/Cuphead.png", 64, 64, sf::Color(50, 50, 200));
        tryLoadTexture("mugman_idle", "Data/Mugman.png", 64, 64, sf::Color(100, 100, 255));
        tryLoadTexture("mugman_run", "Data/Mugman.png", 64, 64, sf::Color(100, 100, 255));
        tryLoadTexture("mugman_jump", "Data/Mugman.png", 64, 64, sf::Color(100, 100, 255));
        
        // Enemy textures
        tryLoadTexture("deadly_daisy", "Data/DeadlyDaisy.png", 48, 48, sf::Color(200, 50, 50));
        tryLoadTexture("aggravating_acorn", "Data/aggravatingacorn.png", 32, 32, sf::Color(139, 69, 19));
        tryLoadTexture("murderous_mushroom", "Data/MurderousMushroom.png", 40, 40, sf::Color(150, 100, 100));
        tryLoadTexture("terrible_tulip", "Data/TerribleTulip.png", 48, 64, sf::Color(200, 100, 150));
        tryLoadTexture("toothy_terror", "Data/ToothyTerror.png", 80, 80, sf::Color(100, 150, 50));
        tryLoadTexture("bothersome_blueberry", "Data/BothersomeBlueberry.png", 36, 36, sf::Color(50, 50, 150));
        tryLoadTexture("acorn_maker", "Data/AcornMaker.png", 64, 80, sf::Color(100, 60, 20));
        
        // Boss textures
        textures["devil_idle"] = createSpritesheetTexture(128, 128, 8, sf::Color(100, 0, 50));
        textures["devil_phase1"] = createSpritesheetTexture(128, 128, 12, sf::Color(150, 0, 50));
        textures["devil_phase2"] = createSpritesheetTexture(160, 160, 12, sf::Color(200, 0, 50));
        
        // Projectile textures - try real files
        tryLoadTexture("projectile_pea", "Data/peashooter.png", 16, 16, sf::Color::Yellow);
        tryLoadTexture("projectile_spread", "Data/Spread.png", 12, 12, sf::Color(255, 200, 0));
        tryLoadTexture("projectile_chaser", "Data/chaser.png", 20, 20, sf::Color::Cyan);
        tryLoadTexture("projectile_lobber", "Data/lobber.png", 24, 24, sf::Color::Green);
        tryLoadTexture("projectile_charge", "Data/charge.png", 16, 16, sf::Color::Blue);
        tryLoadTexture("projectile_roundabout", "Data/roundabout.png", 20, 20, sf::Color::Magenta);
        textures["projectile_enemy"] = createCircleTexture(8, sf::Color::Red);
        textures["projectile_parry"] = createCircleTexture(10, sf::Color(255, 105, 180));
        
        // UI textures
        textures["heart_full"] = createHeartTexture(32, sf::Color::Red);
        textures["heart_empty"] = createHeartTexture(32, sf::Color(50, 50, 50));
        textures["card_empty"] = createColoredTexture(24, 32, sf::Color(50, 50, 50));
        textures["card_full"] = createColoredTexture(24, 32, sf::Color::Yellow);
        
        // Menu/Background textures
        tryLoadTexture("main_menu_bg", "Data/background_sky.png", 1136, 896, sf::Color(30, 30, 60));
        tryLoadTexture("character_select_bg", "Data/background_sky.png", 1136, 896, sf::Color(40, 40, 80));
        textures["overworld_bg"] = createColoredTexture(1136, 896, sf::Color(50, 100, 50));
        tryLoadTexture("forest_layer1", "Data/background_sky.png", 1136, 896, sf::Color(135, 206, 235));
        textures["forest_layer2"] = createColoredTexture(1136, 896, sf::Color(50, 100, 50, 180));
        textures["forest_layer3"] = createColoredTexture(1136, 896, sf::Color(30, 80, 30, 200));
        textures["boss_arena_bg"] = createColoredTexture(1136, 896, sf::Color(50, 0, 30));
        
        // Ground texture
        tryLoadTexture("ground", "Data/ground.png", 1136, 64, sf::Color(139, 69, 19));
        
        // Player texture (single sprite)
        tryLoadTexture("player", "Data/player.png", 64, 64, sf::Color::Blue);
        
        initialized = true;
    }
    
    static sf::Texture& getTexture(const std::string& name) {
        if (!initialized) {
            initialize();
        }
        
        auto it = textures.find(name);
        if (it != textures.end()) {
            return it->second;
        }
        
        // Return a default texture if not found
        static sf::Texture defaultTexture;
        static bool defaultCreated = false;
        if (!defaultCreated) {
            sf::Image img({32, 32}, sf::Color::Magenta);
            (void)defaultTexture.loadFromImage(img);
            defaultCreated = true;
        }
        return defaultTexture;
    }
    
    static bool loadTextureWithFallback(sf::Texture& texture, const std::string& filename, 
                                        const std::string& placeholderName) {
        if (texture.loadFromFile(filename)) {
            return true;
        }
        
        if (!initialized) {
            initialize();
        }
        
        auto it = textures.find(placeholderName);
        if (it != textures.end()) {
            texture = it->second;
            return true;
        }
        
        return false;
    }
    
    // Create ground texture
    static sf::Texture createGroundTexture(unsigned int width, unsigned int height) {
        return createColoredTexture(static_cast<int>(width), static_cast<int>(height), 
                                   sf::Color(101, 67, 33), sf::Color(50, 30, 10));
    }
    
    // Create background texture
    static sf::Texture createBackgroundTexture(unsigned int width, unsigned int height) {
        return createColoredTexture(static_cast<int>(width), static_cast<int>(height), 
                                   sf::Color(135, 206, 235), sf::Color(100, 150, 200));
    }
    
    // Create platform texture
    static sf::Texture createPlatformTexture(unsigned int width, unsigned int height) {
        return createColoredTexture(static_cast<int>(width), static_cast<int>(height), 
                                   sf::Color(80, 80, 80), sf::Color(40, 40, 40));
    }
};

#endif // PLACEHOLDERASSETS_H
