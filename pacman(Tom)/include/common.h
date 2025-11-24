#ifndef COMMON_H
#define COMMON_H

#include <mutex>
#include <atomic>
#include <thread>
#include <chrono>

// game state
enum class GameState {
    RUNNING,
    PAUSED,
    GAME_OVER,
    LEVEL_COMPLETE
};

// movements
enum class Direction {
    UP,
    DOWN,
    LEFT,
    RIGHT,
    NONE
};

// position
struct Position {
    int x;
    int y;
    Position(int x = 0, int y = 0){
        this->x = x;
        this->y = y;
    }

    bool operator==(const Position& other) const {
        return x == other.x && y == other.y;
    }
};

// NEW: Freeze effect
struct FreezeEffect {
    std::atomic<bool> active{false};
    std::chrono::steady_clock::time_point startTime;
    std::chrono::seconds duration{5};  // set to freeze for 5 sec
    
    void activate() {
        active = true;
        startTime = std::chrono::steady_clock::now();
    }
    
    bool isActive() const {
        if (!active) return false;
        
        auto elapsed = std::chrono::steady_clock::now() - startTime;
        return elapsed < duration;
    }
    
    void deactivate() {
        active = false;
    }
    
    int getRemainingSeconds() const {
        if (!active) return 0;
        
        auto elapsed = std::chrono::steady_clock::now() - startTime;
        auto remaining = duration - std::chrono::duration_cast<std::chrono::seconds>(elapsed);
        return std::max(0, static_cast<int>(remaining.count()));
    }
};

// these data can be accessed by all the threads
struct SharedGameData {
    std::atomic<GameState> gameState{GameState::RUNNING};
    std::atomic<int> score{0};
    std::atomic<int> lives{3};
    std::atomic<int> currentLevel{1};
    std::atomic<bool> redrawNeeded{true};
    // info about player and toxins

    //NEW: Freeze effect
    FreezeEffect freezeEffect;

};

// defined in main.cpp
extern SharedGameData g_sharedData;
extern std::mutex g_displayMutex;
extern std::atomic<bool> gameRunning;

#endif