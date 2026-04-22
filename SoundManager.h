// SoundManager.h - Audio Management (SFML 3 Compatible)
// OOP Principles: Singleton pattern, Composition (contains Sound and Music objects)

#ifndef SOUNDMANAGER_H
#define SOUNDMANAGER_H

#include "SFML/Audio.hpp"
#include <map>
#include <string>
#include <vector>
#include <memory>
#include <optional>

class SoundManager {
private:
    // Sound effects
    std::map<std::string, sf::SoundBuffer> soundBuffers;
    
    // Use pointers for sounds since they need SoundBuffer in constructor
    std::vector<std::unique_ptr<sf::Sound>> activeSounds;
    const int MAX_CONCURRENT_SOUNDS = 32;
    
    // Music tracks
    sf::Music backgroundMusic;
    sf::Music bossMusic;
    sf::Music menuMusic;
    
    // Volume settings
    float masterVolume;
    float sfxVolume;
    float musicVolume;
    
    // Private constructor for singleton
    SoundManager() : masterVolume(1.0f), sfxVolume(1.0f), musicVolume(1.0f) {
        // Initialize sound slots (will be populated when played)
        activeSounds.reserve(MAX_CONCURRENT_SOUNDS);
    }
    
    SoundManager(const SoundManager&) = delete;
    SoundManager& operator=(const SoundManager&) = delete;
    
    int findAvailableSoundSlot() {
        // Find a slot that's not playing
        for (size_t i = 0; i < activeSounds.size(); i++) {
            if (activeSounds[i] && activeSounds[i]->getStatus() != sf::Sound::Status::Playing) {
                return static_cast<int>(i);
            }
        }
        // If all are playing, add a new one if under limit
        if (activeSounds.size() < static_cast<size_t>(MAX_CONCURRENT_SOUNDS)) {
            return static_cast<int>(activeSounds.size());
        }
        return 0; // Reuse first slot if all are playing
    }

public:
    static SoundManager& getInstance() {
        static SoundManager instance;
        return instance;
    }
    
    // Load sound effects
    bool loadSound(const std::string& name, const std::string& filename) {
        sf::SoundBuffer buffer;
        if (!buffer.loadFromFile(filename)) {
            return false;
        }
        soundBuffers[name] = std::move(buffer);
        return true;
    }
    
    // Load all game sounds
    bool loadAllSounds() {
        // Player sounds
        loadSound("shoot", "Data/Sounds/shoot.ogg");
        loadSound("jump", "Data/Sounds/jump.ogg");
        loadSound("dash", "Data/Sounds/dash.ogg");
        loadSound("parry", "Data/Sounds/parry.ogg");
        loadSound("parry_success", "Data/Sounds/parry_success.ogg");
        loadSound("hurt", "Data/Sounds/hurt.ogg");
        loadSound("death", "Data/Sounds/death.ogg");
        loadSound("super_activate", "Data/Sounds/super.ogg");
        loadSound("ex_move", "Data/Sounds/ex_move.ogg");
        
        // Weapon sounds
        loadSound("peashooter", "Data/Sounds/peashooter.ogg");
        loadSound("spread", "Data/Sounds/spread.ogg");
        loadSound("chaser", "Data/Sounds/chaser.ogg");
        loadSound("lobber", "Data/Sounds/lobber.ogg");
        loadSound("charge", "Data/Sounds/charge.ogg");
        loadSound("charge_release", "Data/Sounds/charge_release.ogg");
        loadSound("roundabout", "Data/Sounds/roundabout.ogg");
        
        // Enemy sounds
        loadSound("enemy_hit", "Data/Sounds/enemy_hit.ogg");
        loadSound("enemy_death", "Data/Sounds/enemy_death.ogg");
        loadSound("enemy_attack", "Data/Sounds/enemy_attack.ogg");
        
        // Boss sounds
        loadSound("boss_attack", "Data/Sounds/boss_attack.ogg");
        loadSound("boss_hurt", "Data/Sounds/boss_hurt.ogg");
        loadSound("boss_phase", "Data/Sounds/boss_phase_transition.ogg");
        loadSound("boss_death", "Data/Sounds/boss_death.ogg");
        
        // UI sounds
        loadSound("menu_select", "Data/Sounds/menu_select.ogg");
        loadSound("menu_confirm", "Data/Sounds/menu_confirm.ogg");
        loadSound("menu_back", "Data/Sounds/menu_back.ogg");
        loadSound("level_complete", "Data/Sounds/level_complete.ogg");
        loadSound("game_over", "Data/Sounds/game_over.ogg");
        loadSound("score_count", "Data/Sounds/score_count.ogg");
        
        return true;
    }
    
    // Play sound effect
    void playSound(const std::string& name) {
        auto it = soundBuffers.find(name);
        if (it == soundBuffers.end()) return;
        
        int slot = findAvailableSoundSlot();
        
        // Create or replace sound at slot
        if (static_cast<size_t>(slot) >= activeSounds.size()) {
            activeSounds.push_back(std::make_unique<sf::Sound>(it->second));
        } else {
            activeSounds[slot] = std::make_unique<sf::Sound>(it->second);
        }
        
        activeSounds[slot]->setVolume(sfxVolume * masterVolume * 100.0f);
        activeSounds[slot]->play();
    }
    
    // Play sound with custom volume
    void playSound(const std::string& name, float volume) {
        auto it = soundBuffers.find(name);
        if (it == soundBuffers.end()) return;
        
        int slot = findAvailableSoundSlot();
        
        if (static_cast<size_t>(slot) >= activeSounds.size()) {
            activeSounds.push_back(std::make_unique<sf::Sound>(it->second));
        } else {
            activeSounds[slot] = std::make_unique<sf::Sound>(it->second);
        }
        
        activeSounds[slot]->setVolume(volume * sfxVolume * masterVolume * 100.0f);
        activeSounds[slot]->play();
    }
    
    // Music control (SFML 3: openFromFile instead of loadFromFile)
    bool loadBackgroundMusic(const std::string& filename) {
        return backgroundMusic.openFromFile(filename);
    }
    
    bool loadBossMusic(const std::string& filename) {
        return bossMusic.openFromFile(filename);
    }
    
    bool loadMenuMusic(const std::string& filename) {
        return menuMusic.openFromFile(filename);
    }
    
    void playBackgroundMusic() {
        backgroundMusic.setLooping(true);  // SFML 3: setLooping instead of setLoop
        backgroundMusic.setVolume(musicVolume * masterVolume * 100.0f);
        backgroundMusic.play();
    }
    
    void playBossMusic() {
        backgroundMusic.stop();
        bossMusic.setLooping(true);
        bossMusic.setVolume(musicVolume * masterVolume * 100.0f);
        bossMusic.play();
    }
    
    void playMenuMusic() {
        stopAllMusic();
        menuMusic.setLooping(true);
        menuMusic.setVolume(musicVolume * masterVolume * 100.0f);
        menuMusic.play();
    }
    
    void stopBackgroundMusic() {
        backgroundMusic.stop();
    }
    
    void stopBossMusic() {
        bossMusic.stop();
    }
    
    void stopMenuMusic() {
        menuMusic.stop();
    }
    
    void stopAllMusic() {
        backgroundMusic.stop();
        bossMusic.stop();
        menuMusic.stop();
    }
    
    void pauseMusic() {
        backgroundMusic.pause();
        bossMusic.pause();
        menuMusic.pause();
    }
    
    void resumeMusic() {
        // SFML 3: Status::Paused instead of Music::Paused
        if (backgroundMusic.getStatus() == sf::Music::Status::Paused) {
            backgroundMusic.play();
        }
        if (bossMusic.getStatus() == sf::Music::Status::Paused) {
            bossMusic.play();
        }
        if (menuMusic.getStatus() == sf::Music::Status::Paused) {
            menuMusic.play();
        }
    }
    
    // Volume control
    void setMasterVolume(float volume) {
        masterVolume = volume;
        updateVolumes();
    }
    
    void setSFXVolume(float volume) {
        sfxVolume = volume;
    }
    
    void setMusicVolume(float volume) {
        musicVolume = volume;
        updateVolumes();
    }
    
    float getMasterVolume() const { return masterVolume; }
    float getSFXVolume() const { return sfxVolume; }
    float getMusicVolume() const { return musicVolume; }
    
private:
    void updateVolumes() {
        float vol = musicVolume * masterVolume * 100.0f;
        backgroundMusic.setVolume(vol);
        bossMusic.setVolume(vol);
        menuMusic.setVolume(vol);
    }
};

#endif // SOUNDMANAGER_H
