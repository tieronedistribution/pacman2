#include "map.h"
#include <iostream>
// NEW: extra libraries for BFS path 
#include <queue>
#include <random>
#include <algorithm>

// map components:
// edge : +
// wall : =
// cookies : .
// toxins : #
// player : @
// NEW: freeze cookie : ? 
// NEW: Powerup cookie : *


Map::Map(){
    initializeLevel(1); //
}

void Map::initializeLevel(int level){ //
    // NEW: initialise all cells (oignally only edges)
    for (int y = 0; y < HEIGHT; y++) {  
        for (int x = 0; x < WIDTH; x++) {
            if (x == 0 || x == WIDTH-1 || y == 0 || y == HEIGHT-1) {
                grid[y][x] = '+'; // edge
            }
            //NEW: initialise interior to spaces
            else{
                grid[y][x] = ' ';
            }
        }
    }
}

void Map::addWall(const Wall& wall){
    grid[wall.getY()][wall.getX()] = '='; //wall
    walls.push_back(wall); //NEW: add to vector
}

void Map::addCookie(const Cookie& cookie){
    // NEW: add cookie based on cookie type
    char symbol;
    if (cookie.isFreezeCookie()) {
        symbol = '?';  
    } else if (cookie.isPowerUpCookie()) {
        symbol = '*'; 
    } else {
        symbol = '.';
    }
    
    grid[cookie.getY()][cookie.getX()] = symbol;
    cookies.push_back(cookie);  // FIXED: Add to vector
}

bool Map::isValidMove(int x, int y) const{
    // check if the movement is valid
    return x > 0 && x < WIDTH && y > 0 && y < HEIGHT && !isWall(x, y);
}

bool Map::isEdge(int x, int y) const{
    // check if the component at the position is a edge
    return getCell(x, y) == '+';
}

bool Map::isWall(int x, int y) const{
    // check if the component at the position is a wall
    return getCell(x, y) == '=';
}

bool Map::isCookie(int x, int y) const{
    // check if the component at the position is a cookie
    char cell = getCell(x, y);
    return cell == '.' || cell == '*' || cell == '?'; //NEW: all cookie types
}

// NEW: cehck for freeze cookie
bool Map::isFreezeCookie(int x, int y) const{
    return getCell(x,y) == '?';
}

char Map::getCell(int x, int y) const{
    // return the component at that position
    if (x >= 0 && x < WIDTH && y >= 0 && y < HEIGHT){
        return grid[y][x];
    }
    return ' '; // if out of range then return space
}
 
void Map::setCell(int x, int y, char value){
    // fulfill the map with the 'value' passed in
    if (x >= 0 && x < WIDTH && y >= 0 && y < HEIGHT){
        grid[y][x] = value;
    }
}

void Map::clearCell(int x, int y){
    // fulfill the map with " "
    setCell(x, y, ' ');
}

//NEW: IMPLEMENTATING RANDOM WALL GENERATION

//NEW: check if occupied
bool Map::isPositionOccupied(int x, int y) const {
    if (x <= 0 || x >= WIDTH-1 || y <= 0 || y >= HEIGHT-1) {
        return true;  
    }
    char cell = getCell(x, y);
    return cell != ' '; 
}
//NEW: BFS Pathfind, if target is reachable from the start  
bool Map::isReachable(int startX, int startY, int targetX, int targetY) const {
    if (startX <= 0 || startX >= WIDTH-1 || startY <= 0 || startY >= HEIGHT-1) return false;
    if (targetX <= 0 || targetX >= WIDTH-1 || targetY <= 0 || targetY >= HEIGHT-1) return false;
    
    if (isWall(targetX, targetY)) return false;
    
    std::queue<std::pair<int, int>> q;
    std::set<std::pair<int, int>> visited;
    
    q.push({startX, startY});
    visited.insert({startX, startY});
    
    int dx[] = {0, 0, 1, -1};
    int dy[] = {1, -1, 0, 0};
    
    while (!q.empty()) {
        auto [x, y] = q.front();
        q.pop();
        
        if (x == targetX && y == targetY) {
            return true;
        }
        
        for (int i = 0; i < 4; i++) {
            int nx = x + dx[i];
            int ny = y + dy[i];
            
            if (nx > 0 && nx < WIDTH-1 && ny > 0 && ny < HEIGHT-1 &&
                !isWall(nx, ny) && visited.find({nx, ny}) == visited.end()) {
                
                visited.insert({nx, ny});
                q.push({nx, ny});
            }
        }
    }
    
    return false; 
}

//NEW: Validate if all cookies are reachable from player xy position
bool Map::areAllCookiesReachable(int playerX, int playerY) const {
    for (const auto& cookie : cookies) {
        if (!isReachable(playerX, playerY, cookie.getX(), cookie.getY())) {
            return false;  // Found unreachable cookie
        }
    }
    return true;  // All cookies reachable
}

//NEW: different wall each game, reachability check, more walls at higher levels, valid ate cookies reachability
void Map::generateRandomWalls(int level, int playerX, int playerY) {
    //NEW: clear the original walls
    clearWalls();

    //NEW: higher difficulty, more walls
    int baseWalls = 10;
    int wallsPerLevel = 5;
    int targetWallCount = baseWalls + (level - 1) * wallsPerLevel;

    //NEW: avoid too crowded with walls
    int maxWalls = (WIDTH - 2) * (HEIGHT - 2) / 2;
    targetWallCount = std::min(targetWallCount, maxWalls);

    //NEW: random walls with time-based seed
    std::random_device rd;
    std::mt19937 rng(rd() ^ (std::chrono::steady_clock::now().time_since_epoch().count()));
    std::uniform_int_distribution<int> distX(2, WIDTH - 3);
    std::uniform_int_distribution<int> distY(2, HEIGHT - 3);

    //NEW: no infinite loops
    int attempts = 0;
    int maxAttempts = targetWallCount * 10; 
    
    while (walls.size() < static_cast<size_t>(targetWallCount) && attempts < maxAttempts) {
        attempts++;
        
        int x = distX(rng);
        int y = distY(rng);
        
        // Skip if position is occupied or too close to player
        if (isPositionOccupied(x, y)) continue;
        if (std::abs(x - playerX) <= 1 && std::abs(y - playerY) <= 1) continue;
        
        // Place wall as a trial
        Wall testWall(x, y);
        addWall(testWall);
        
        // Validate reachability
        if (!areAllCookiesReachable(playerX, playerY)) {
            grid[y][x] = ' ';
            walls.pop_back();
            continue;
        }
        
    }
}

void Map::display() const{
    // display the map
    using std::cout;

    std::lock_guard<std::mutex> lock(g_displayMutex);

    system("clear");
    
    cout << "=== PACMAN === Score: " << g_sharedData.score << std::endl;
    cout << " Lives left: " << g_sharedData.lives << std::endl;
    cout << " Level: " << g_sharedData.currentLevel << "\n\n";
    
    for (int y = 0; y < HEIGHT; y++){
        for (int x = 0; x < WIDTH; x++){
            cout << grid[y][x] << ' ';
        }
        cout << '\n';
    }
    cout << std::endl;
}