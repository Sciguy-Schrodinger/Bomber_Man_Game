#include <iostream>
#include <ctime>
#include <stdlib.h>
#include <cmath>
#include <algorithm>
#include <vector>
#include <unistd.h>
#include "raylib.h"
#include "raymath.h"

using namespace std;

const int off_set = 50;
int width = 1000;
int game_height = 1000;
int FPS = 60;
float spacing = 50.0f;
int x_char = 0;
int y_char = spacing;
int x_b;
int y_b;
int x_e;
int y_e;
int x_bad;
int y_bad;
int num_of_enemies;
const int MAX_ENEMIES = 20;
Vector2 enemy_positions[MAX_ENEMIES];
bool isBlockedByBomb = false;
int range_up;
int range_down;
int range_left;
int range_right;

Vector2 char_pos = {(float)x_char,(float)y_char + off_set};
Vector2 bomb_pos = {(float)x_b,(float)y_b};
Vector2 explosion_pos = {(float)x_e,(float)y_e};

int enemy_x[MAX_ENEMIES];
int enemy_y[MAX_ENEMIES];

int rand_x[MAX_ENEMIES];
int rand_y[MAX_ENEMIES];

Texture2D Bomb;
Texture2D Explosion;
Texture2D Enemy;

int cols = width/(int)spacing;
int rows = game_height/(int)spacing;

int killed = 0;

struct Node{
    int x;
    int y;
    float g_cost = 0;
    float h_cost = 0;
    Node* parent = NULL;
    bool walkable = true;
    bool solid = false;
  
    float f_cost() const{
      return g_cost + h_cost;
    }    
};

struct EnemyUnit{
  Vector2 pos;
  std::vector<Node*> path;
  int path_index = 1;
  float speed = 100.0;
  Vector2 target_pos;
  double last_relocation_time = 0;
  bool affected = false;
};

struct Bombs{
  double bomb_timer = 0;
  bool place_bomb = false;
  bool explosion_active = false;
  double explosion_start_time = 0;
  std::vector<Vector2> explosion_tiles;
  Vector2 pos;
  double time_placed;
  bool exploded;
};

std::vector<std::vector<int>> map;
std::vector<std::vector<Node>> nodes;
std::vector<EnemyUnit> enemies_list;
std::vector<Bombs> bombs;

std::vector<std::pair<int, int>> valid_neighbors(int x, int y,std::vector<std::vector<Node>>& nodes) {
    std::vector<std::pair<int, int>> neighbors;

    const int dx[] = { 0,  0, -1, 1 };  // Up, down, left, right
    const int dy[] = { -1, 1,  0, 0 };

    for (int i = 0; i < 4; i++) {
        int nx = x + dx[i];
        int ny = y + dy[i];

        // Check bounds
        if (nx >= 0 && nx < cols && ny >= 0 && ny < rows) {
            if (nodes[ny][nx].walkable) {
                neighbors.push_back({nx, ny});
            }
        }
    }

    return neighbors;
}

 float heuristic(int x_curr, int y_curr, int x_goal, int y_goal){
   return abs(x_curr - x_goal) + abs(y_curr - y_goal);
 }

 std::vector<Node*> reconstruct_path(Node* current) {
    std::vector<Node*> path;
    while (current != nullptr) {
        path.push_back(current);
        current = current->parent;
    }
    std::reverse(path.begin(), path.end());
    return path;
}

std::vector<Node*> A_star(std::vector<std::vector<Node>>& nodes, int startX, int startY, int goalX, int goalY){
  std::vector<Node*> openSet;
std::vector<std::vector<bool>> closedSet(rows, std::vector<bool>(cols, false));

Node* startNode = &nodes[startY][startX];
startNode->g_cost = 0;
startNode->h_cost = heuristic(startX, startY, goalX, goalY);
openSet.push_back(startNode);

   while (!openSet.empty()) {
    // 1. Find node in openSet with lowest f_cost (g_cost + h_cost)
    Node* current = openSet[0];
    int currentIndex = 0;
    for (int i = 1; i < (int)openSet.size(); i++) {
        if (openSet[i]->f_cost() < current->f_cost() ||
           (openSet[i]->f_cost() == current->f_cost() && openSet[i]->h_cost < current->h_cost)) {
            current = openSet[i];
            currentIndex = i;
        }
    }

    // 2. Remove current from openSet and mark it in closedSet
    openSet.erase(openSet.begin() + currentIndex);
    closedSet[current->y][current->x] = true;

    // 3. Check if current is the goal
    if (current->x == goalX && current->y == goalY) {
        // Reconstruct path here and return
        return reconstruct_path(current);
    }

    // 4. Loop through neighbors of current
    auto neighbors = valid_neighbors(current->x, current->y, nodes);
    for (auto& neighbor_pos : neighbors) {
        int nx = neighbor_pos.first;
        int ny = neighbor_pos.second;

        if (closedSet[ny][nx]) {
            continue; // Ignore if neighbor already evaluated
        }

        Node* neighbor = &nodes[ny][nx];

        // Calculate tentative g_cost
        float tentative_g = current->g_cost + 1;  // Assuming uniform cost for each step

        // If neighbor not in openSet or tentative_g is better
        bool inOpenSet = std::find(openSet.begin(), openSet.end(), neighbor) != openSet.end();

        if (!inOpenSet || tentative_g < neighbor->g_cost) {
            neighbor->parent = current;
            neighbor->g_cost = tentative_g;
            neighbor->h_cost = heuristic(nx, ny, goalX, goalY);

            if (!inOpenSet) {
                openSet.push_back(neighbor);
            }
        }
    }
}
   return std::vector<Node*>();
 }
   
void setup(){
  for(int i = 0; i < game_height; i += spacing){
    DrawLine(0,i,width,i,BLACK);
    for(int j = 0; j < width; j += spacing){
    if(i % 100 == 0 && j % 100 == 0){
      DrawRectangle(j,i + off_set,spacing,spacing,BLACK);
    }
  }
  }
}

void enemies(std::vector<std::vector<Node>> & nodes, Vector2 player_pos) {
    int goalX = (int)(player_pos.x / spacing);
    int goalY = (int)((player_pos.y - off_set)/ spacing);

    for (int i = 0; i < (int)enemies_list.size(); i++) {
        EnemyUnit& e = enemies_list[i];

        int startX = (int)(e.pos.x / spacing);
        int startY = (int)((e.pos.y - off_set)/ spacing);

	for (int i = 0; i < rows; i++) {
	  for (int j = 0; j < cols; j++) {
        nodes[i][j].g_cost = std::numeric_limits<float>::max();  // Or a large number
        nodes[i][j].h_cost = 0;
        nodes[i][j].parent = nullptr;
    }
}
	float speed = 100.0f; // pixels/sec
	float dt = GetFrameTime();
	Vector2 direction = Vector2Subtract(e.target_pos, e.pos);
	float distance = Vector2Length(direction);

        // If path is empty or exhausted, recalculate
        if (e.path.empty() || e.path_index >= e.path.size()) {
            e.path = A_star(nodes, startX, startY, goalX, goalY);
            e.path_index = 1;
        }

	 if (!e.path.empty() && e.path_index < e.path.size() && !isBlockedByBomb) {
        Node* next = e.path[e.path_index];
        e.target_pos = Vector2{ next->x * spacing, next->y * spacing + off_set};
    }
	 
        // Move along the path
	if (distance < 1.0f) {
    e.pos = e.target_pos;
    e.path_index++;
    if (e.path_index < e.path.size()) {
        Node* next_step = e.path[e.path_index];
        e.target_pos = Vector2{ next_step->x * spacing, next_step->y * spacing + off_set};
    }
} else {
    Vector2 step = Vector2Scale(Vector2Normalize(direction), speed * dt);
    e.pos = Vector2Add(e.pos, step);
}

        // Draw enemy
        DrawTextureEx(Enemy, e.pos, 0, 0.5, WHITE);
    }
}

void relocate_enemy(EnemyUnit& e, const std::vector<std::vector<Node>>& nodes, int spacing) {
    int maxY = nodes.size();
    int maxX = nodes[0].size();

    while(true){
        int x = rand() % maxX;
        int y = rand() % maxY;

	Vector2 newPos = { (float)x * spacing * 1.0f, (float)y * spacing * 1.0f };

        // If the node is walkable and not inside explosion tiles
        bool inExplosion = false;
	for(auto& b : bombs){
        for(const Vector2& pos : b.explosion_tiles){
            if (Vector2Equals(pos, newPos)) {
                inExplosion = true;
                break;
            }
        }
	}
	
        if (nodes[y][x].walkable && !inExplosion) {
            e.pos = newPos;
            e.path.clear();
            e.path_index = 1;
            break;
        }
    }
}

void place_and_detonate_bomb(int x_b, int y_b, std::vector<std::vector<Node>>& nodes) {
  for(auto& b: bombs){
    b.explosion_tiles.clear();  // Clear previous explosion
    int bombX = x_b / spacing;
    int bombY = (y_b - off_set)/ spacing;

    auto add_tile = [&](int x, int y) {
        if (x >= 0 && x < cols && y >= 0 && y < rows && !nodes[y][x].solid) {
           Vector2 pos = { (float)x * spacing * 1.0f, (float)y * spacing * 1.0f + off_set};
            b.explosion_tiles.push_back(pos);
            DrawTextureEx(Explosion, pos, 0, 0.5, WHITE);
        }
    };
  

    add_tile(bombX, bombY);  // center
    nodes[bombX][bombY].solid = true;
    
    for(int i = 1; i <= range_up; ++i){
        int y = bombY - i;
	if(y < 0 || y >= rows) break;
        if(map[y][bombX] == 0) break;
        if(nodes[y][bombX].solid) break;
        add_tile(bombX, y);
    
    }
    for(int i = 1; i <= range_down; ++i){
        int y = bombY + i;
	if(y < 0 || y >= rows) break;
	if(map[y][bombX] == 0) break;
        if(nodes[y][bombX].solid) break;
        add_tile(bombX, y);
    
    }
    for(int i = 1; i <= range_left; ++i){
        int x = bombX - i;
	if(x < 0 || x >= cols) break;
	if(map[bombY][x] == 0) break;
        if(nodes[bombY][x].solid) break;
        add_tile(x, bombY);
    
    }
    for(int i = 1; i <= range_right; ++i){
        int x = bombX + i;
	if(x < 0 || x >= cols) break;
	if(map[bombY][x] == 0) break;
        if(nodes[bombY][x].solid) break;
        add_tile(x, bombY);
    }
}
}

int main(){
  srand(time(NULL));
  InitAudioDevice();
  Sound char_death = LoadSound("char_death.mp3");
  Sound Explosion_ = LoadSound("explosion.mp3");
  Sound enemy_death = LoadSound("enemy_death.mp3");
  Sound detonate_bomb = LoadSound("detonate.mp3");
  Sound place_bomb = LoadSound("drop_bomb.mp3");
  
  
  InitWindow(width, game_height + off_set, "Bomber Man");
  SetTargetFPS(FPS);

  Image character = LoadImage("bomber_man.png");
  ImageResize(&character,2*spacing,2*spacing);
  Texture2D Character = LoadTextureFromImage(character);

  Image bomb = LoadImage("bomb.png");
  ImageResize(&bomb,2*spacing,2*spacing);
  Bomb = LoadTextureFromImage(bomb);

  Image explosion = LoadImage("explosion.png");
  ImageResize(&explosion,2*spacing,2*spacing);
  Explosion = LoadTextureFromImage(explosion);

  Image enemy = LoadImage("enemy.png");
  ImageResize(&enemy,2*spacing,2*spacing);
  Enemy = LoadTextureFromImage(enemy);
  
  num_of_enemies = 5 + rand()%MAX_ENEMIES;

  for(int i = 0; i < num_of_enemies; i++){
     do {
        rand_x[i] = spacing * (rand() % int(width / spacing));
        rand_y[i] = spacing * (rand() % int(game_height / spacing));
    } while ((rand_x[i] % 100 == 0) && (rand_y[i] % 100 == 0));
     
  enemy_positions[i] =Vector2{(float)rand_x[i],(float)rand_y[i]+off_set};
  }

  map.resize(rows, std::vector<int>(cols));
  nodes.resize(rows, std::vector<Node>(cols));

  
  for(int i = 0; i < rows; i++){
  for(int j = 0; j < cols; j++){
    if(int(i*spacing) % 100 == 0 && int(j*spacing) % 100 == 0){
      map[i][j] = 0;
    }
    else{
      map[i][j] = 1;
  }
 }
 }

    for(int i = 0; i < rows; i ++){
    for(int j = 0; j < cols; j++){
      nodes[i][j].x = j;
      nodes[i][j].y = i;
      nodes[i][j].walkable = (map[i][j] == 1);
      nodes[i][j].g_cost = 0;
      nodes[i][j].h_cost = 0;
      nodes[i][j].parent = NULL;
    }
  }

       num_of_enemies = 1 + rand() % MAX_ENEMIES;

    for (int i = 0; i < num_of_enemies; i++) {
      int rx;
      int ry;

      do{
	rx = rand() % cols;
	ry = rand() % rows;
      } while(map[ry][rx] == 0);
      
      enemies_list.push_back(EnemyUnit{Vector2{(float)(rx*spacing), (float)(ry*spacing + off_set)}, {}, 1});
}
    
  while (!WindowShouldClose()){
    int seconds  = (int)GetTime() % 60;
    int minutes  = (int)GetTime() / 60;
    float current_time = GetTime();
    
    int new_x = x_char;
    int new_y = y_char;

    int bomb_x = new_x;
    int bomb_y = new_y;
    
    if(IsKeyPressed(KEY_LEFT)){
      new_x -= spacing;
    }
    if(IsKeyPressed(KEY_RIGHT)){
      new_x += spacing;
    }
    if(IsKeyPressed(KEY_UP)){
      new_y -= spacing;
    }
    if(IsKeyPressed(KEY_DOWN)){
      new_y += spacing;
    }
    if(IsKeyPressed(KEY_SPACE)){
      int grid_x = new_x / spacing;
      int grid_y = new_y / spacing;

      if (grid_x < 0 || grid_x >= cols || grid_y < 0 || grid_y >= rows){
   
    }
     else if (grid_y >= 0 && grid_y < rows && grid_x >= 0 && grid_x < cols && map[grid_y][grid_x] == 1) {
       PlaySound(place_bomb);
      Bombs new_bomb;
      new_bomb.pos = Vector2{(float)(bomb_x), (float)(bomb_y) + off_set};
      int grid_x = (int)(new_bomb.pos.x / spacing);
      int grid_y = (int)(new_bomb.pos.y / spacing);
      nodes[grid_y][grid_x].solid = true;
      new_bomb.time_placed = GetTime();
      new_bomb.place_bomb = true;
      bombs.push_back(new_bomb);

      range_up = 1 + rand()%5;
      range_down = 1 + rand()%5;
      range_left = 1 + rand()%5;
      range_right = 1 + rand()%5;
    }
    }

    isBlockedByBomb = false;
for (const auto& b : bombs) {
    if (!b.explosion_active) { // only block if bomb hasn't exploded yet
        if ((int)b.pos.x == new_x && (int)b.pos.y == new_y + off_set) {
            isBlockedByBomb = true;
            break;
        }
    }
    isBlockedByBomb = false;
 for(auto& e: enemies_list){
   if (!b.explosion_active) { // only block if bomb hasn't exploded yet
        if ((int)b.pos.x == e.pos.x && (int)b.pos.y == e.pos.y + off_set) {
            isBlockedByBomb = true;
            break;
        }
   }
 }
 }
 
if (new_x >= 0 && new_x < width &&
    new_y >= 0 && new_y <= game_height &&
    !(new_x % 100 == 0 && new_y % 100 == 0) &&
    !isBlockedByBomb) {

	x_char = new_x;
	y_char = new_y;
	char_pos = {(float)x_char,(float)y_char + off_set};

}
 
    BeginDrawing();
    ClearBackground(WHITE);
    setup();
    DrawText(TextFormat("Score: %02i", killed), 20, 10, 25, BLACK);
    DrawText(TextFormat("Time: %02i:%02i", minutes,seconds),850,10,20,BLACK);
    DrawTextureEx(Character,char_pos,0,0.5,WHITE);
    enemies(nodes,char_pos);

    for(auto& b : bombs){
    if(b.place_bomb){
      if(GetTime() - b.time_placed < 3){
        // Bomb is ticking
        DrawTextureEx(Bomb, b.pos, 0, 0.5f, WHITE);
    }
    else if(!b.explosion_active){
        // Explosion starts
      b.explosion_tiles = {b.pos};
        b.explosion_active = true;
        b.explosion_start_time = current_time;
    }
      
    else if(b.explosion_active && current_time - b.explosion_start_time < 2){
      PlaySound(detonate_bomb);
        // Explosion ongoing
        place_and_detonate_bomb((int)b.pos.x, (int)b.pos.y, nodes);
    }
    else {
        // Explosion ended
        b.place_bomb = false;
        b.exploded = false;
        b.explosion_active = false;
        b.explosion_tiles.clear();
	for(auto& e : enemies_list){
        e.affected = false;
	int bombX = b.pos.x / spacing;
	int bombY = (b.pos.y - off_set) / spacing;
	nodes[bombY][bombX].solid = false;

	    }
    }
}
    }
    
    Rectangle playerRect = { char_pos.x, char_pos.y,spacing,spacing};
    Rectangle bombRect = {bomb_pos.x,bomb_pos.y,2*spacing,2*spacing};

    for(auto& b : bombs){
    for (const Vector2& explosion_tile : b.explosion_tiles) {
    Rectangle explosionRect = {explosion_tile.x, explosion_tile.y, spacing, spacing};
    for (auto& e : enemies_list) {
        Rectangle enemyRect = { e.pos.x, e.pos.y, spacing, spacing };
        if (CheckCollisionRecs(explosionRect, enemyRect) && b.explosion_active && !e.affected) {
	  killed++;
	  PlaySound(enemy_death);
            double now = GetTime();
            if(now - e.last_relocation_time > 1.0){
                relocate_enemy(e, nodes, spacing);
                e.last_relocation_time = now;
                e.affected = true;
            }
	}
        }
    }
}
    for (auto& e : enemies_list) {
    Rectangle enemyRect = { e.pos.x, e.pos.y, spacing, spacing };

    // Enemy touches player
    if (CheckCollisionRecs(enemyRect, playerRect)) {
      PlaySound(char_death);
      int seconds  = (int)GetTime() % 60;
      int minutes  = (int)GetTime() / 60;
      DrawText(TextFormat("You survived for: %02i:%02i", minutes,seconds),width/2-350,game_height/2,50,BLACK);
          EndDrawing();
      usleep(2000000);
      CloseWindow();  
            exit(0);
    }
}

// Explosion hits player
    for(auto& b : bombs){
      if (b.explosion_active) {
    for (const Vector2& explosion_tile : b.explosion_tiles) {
        Rectangle explosionRect = { explosion_tile.x, explosion_tile.y, spacing, spacing };

        if (CheckCollisionRecs(explosionRect, playerRect)) {
	  PlaySound(char_death);
	   int seconds  = (int)GetTime() % 60;
	   int minutes  = (int)GetTime() / 60;
	   DrawText(TextFormat("You survived for: %02i:%02i", minutes,seconds),width/2-350,game_height/2,50,BLACK);
	   usleep(2000000);
	       EndDrawing();
            CloseWindow();  
            exit(0);
        }
    }
}
      }

    EndDrawing();
  }
  return 0;
}

