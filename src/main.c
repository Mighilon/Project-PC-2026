#include "../raylib/include/raylib.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

// TODO:MY super TODO list
// - Make the word standard V Done(somewhat) [-100, 100]
//   - research how to do the camera V
//   - make the camera2D V
//   - How to make a proper mapping
//     from the world to the screen  V (good enough)
// - Draw a triangle player V 
//   - Make the triangle move V Done
//   - Make the triangle shoot lasers V Done
// - Add enemies squares X
// - Add Asteroids
//   - Calculate a trajectory through the screen V
//   - Add randomnes V
//   - Add a mesh to the asteroids V
//   - Add rotation to asteroids V
// - Add collision system V
// - Add a proper time system V (enough to be consider a timer system)
// - Add Death Screen (Don't add restart button, not a priority) V
// - Add some kind of particle which makes you spin and loose control X (Don't have time)
// - Reorder the update functions ~
//
// - spawn a new laser from the current position of the player V
// - update the position of next lasers V
// - don't forget to delete the lasers V sure
// - make a container which stores the lasers V (array go the best)
//

const int screenWidth = 1280;
const int screenHeight = 720;

const float worldSize = 100;
const float playerSize = 20;

const float laserSpeed = 10.f;
const int laserDelay = 20; // frames

const float asteroidOffset = 1500 / 2.f; // 1468.6
const float asteroidSize = 20;
bool alive = true;
int score=0;
int globalTimer = 0;
int timerLaser = 0;

// https://raylibhelp.com/reference/Camera2D/Camera2D.htm
Camera2D camera = {{screenWidth / 2., screenHeight / 2.}, {0, 0}, 0, 1.f};

Vector2 rotate(Vector2 target, Vector2 references, float rotation) {
    Vector2 a = {target.x - references.x, target.y - references.y};
    return (Vector2){a.x * cos(rotation) - a.y * sin(rotation) + references.x,
                     a.x * sin(rotation) + a.y * cos(rotation) + references.y};
}

Vector2 MyGetWorldToScreen2D(Vector2 v2, Camera2D camera) {
    return GetWorldToScreen2D((struct Vector2){v2.x, -v2.y}, camera);
}

// ============================== Player stuff BEGIN ===============================
typedef struct Player {
    Vector2 pos, initialMesh[3], mesh[3];
    Color color;
    float rotation;
    void (*UpdateMesh)(struct Player *self);
} Player;

void PlayerUpdateMesh_impl(Player *self) {
    for (int i = 0; i < 3; ++i) {
        self->mesh[i] =
            (Vector2){self->initialMesh[i].x + self->pos.x, self->initialMesh[i].y + self->pos.y};
        self->mesh[i] = rotate(self->mesh[i], self->pos, self->rotation);
    }
}

Player player = {.pos = {0.0, 0.0},
                 .initialMesh = {{0 * playerSize, 1.5 * playerSize}, // 1.1547
                                 {-1 * playerSize, -0.5774 * playerSize},
                                 {1 * playerSize, -0.5774 * playerSize}},
                 .mesh = {{0, 0}, {0, 0}, {0, 0}},
                 .color = BLUE,
                 .UpdateMesh = PlayerUpdateMesh_impl};

void DrawPlayer() {
    DrawTriangle(MyGetWorldToScreen2D(player.mesh[0], camera),
                 MyGetWorldToScreen2D(player.mesh[1], camera),
                 MyGetWorldToScreen2D(player.mesh[2], camera), DARKGRAY);
    Vector2 pos = player.pos;
    DrawText(TextFormat("Player Position: (%.2f, %.2f)", pos.x, pos.y), 10, 10, 20, DARKGRAY);
    pos = MyGetWorldToScreen2D(pos, camera);
}

// =============================== Player stuff END ===============================
//
// =============================== Laser BEGIN ===============================

// Possible Would Be a good Idea to have a container and not
// a pointer for every Laser
typedef struct Laser {
    Vector2 pos, initialMesh[4], mesh[4];
    float rotation, speed;
    void (*UpdateMesh)(struct Laser *self);
} Laser;

void LaserUpdateMesh_impl(Laser *self) {
    for (int i = 0; i < 4; ++i) {
        self->mesh[i] =
            (Vector2){self->initialMesh[i].x + self->pos.x, self->initialMesh[i].y + self->pos.y};
        self->mesh[i] = rotate(self->mesh[i], self->pos, self->rotation);
    }
}

int lasersCnt = 0;
Laser *lasers[1024]; // let's be sure that we don't go over it

void FreeLaser(int id) {
    if (id >= 0 && id < lasersCnt) {
        free(lasers[id]);
        lasers[id] = 0;
        printf("Laser free %d\n", id);
    }
}

void UpdateLasers() {
    for (int i = 0; i <= lasersCnt; ++i) {
        if (lasers[i] != 0) {
            lasers[i]->pos.y += laserSpeed * cos(lasers[i]->rotation);
            lasers[i]->pos.x += laserSpeed * -sin(lasers[i]->rotation);
            lasers[i]->pos.y += laserSpeed * cos(lasers[i]->rotation);
            lasers[i]->pos.x += laserSpeed * -sin(lasers[i]->rotation);

            if (abs((int)lasers[i]->pos.x) > screenWidth ||
                abs((int)lasers[i]->pos.y) > screenHeight) {
                FreeLaser(i);
                continue;
            }
            lasers[i]->UpdateMesh(lasers[i]);
        }
    }
}
void DrawLasers() {
    for (int i = 0; i <= lasersCnt; ++i) {
        if (lasers[i] != 0) {
            Vector2 mesh[4];
            for (int j = 0; j < 4; ++j)
                mesh[j] = MyGetWorldToScreen2D(lasers[i]->mesh[j], camera);
            DrawTriangle(mesh[0], mesh[2], mesh[1], RED);
            DrawTriangle(mesh[0], mesh[3], mesh[2], RED);
        }
    }
}
void SpwanLaser(){
    Laser *laser = malloc(sizeof(Laser));
    *laser = (Laser){.pos = player.pos,
                     .initialMesh = {{-2, -10}, {-2, 10}, {2, 10}, {2, -10}},
                     .mesh = {{0, 0}, {0, 0}, {0, 0}, {0, 0}},
                     .rotation = player.rotation,
                     .speed = 10,
                     .UpdateMesh = LaserUpdateMesh_impl};
    bool foundSpace = false;
    for (int i = 0; i < lasersCnt; ++i) {
        if (lasers[i] == 0) {
            lasers[i] = laser;
            foundSpace = true;
            break;
        }
    }
    if (!foundSpace) {
        lasers[lasersCnt++] = laser;
    }
}

// =============================== Asteroid BEGIN ===============================
//
typedef struct Asteroid {
    Vector2 pos, initialMesh[5], mesh[5];
    float rotation, speed, rotationSpeed, direction, size;
    void (*UpdateMesh)(struct Asteroid *self);
} Asteroid;

void AsteroidUpdateMesh_impl(Asteroid *self) {
    for (int i = 0; i < 5; ++i) {
        self->mesh[i] =
            (Vector2){self->initialMesh[i].x*self->size + self->pos.x, self->initialMesh[i].y*self->size + self->pos.y};
        self->mesh[i] = rotate(self->mesh[i], self->pos, self->rotation);
    }
}

int asteroidsCnt = 0;
Asteroid *asteroids[1024]; // let's pray that we don't go over it

void FreeAsteroid(int id) {
    if (id >= 0 && id < asteroidsCnt) {
        free(asteroids[id]);
        asteroids[id] = 0;
        printf("Asteroid free %d\n", id);
    }
}

void UpdateAsteroids() {
    for (int i = 0; i <= asteroidsCnt; ++i) {
        if (asteroids[i] != 0) {
            float speed = asteroids[i]->speed;
            asteroids[i]->rotation += asteroids[i]->rotationSpeed*10;
            asteroids[i]->direction += asteroids[i]->rotationSpeed;
            asteroids[i]->pos.y += speed * cos(asteroids[i]->direction);
            asteroids[i]->pos.x += speed * -sin(asteroids[i]->direction);
            asteroids[i]->pos.y += speed * cos(asteroids[i]->direction);
            asteroids[i]->pos.x += speed * -sin(asteroids[i]->direction);
            if (abs((int)asteroids[i]->pos.x) > screenWidth * 0.6 ||
                abs((int)asteroids[i]->pos.y) >
                    screenWidth * 0.6) { // max of screenWidth and screenWidth
                FreeAsteroid(i);
                continue;
            }
            asteroids[i]->UpdateMesh(asteroids[i]);
        }
    }
}

void SpawnAsteroid() {
    float rotation = GetRandomValue(0, 1000) / 1000.f * PI * 2;
    float speed = GetRandomValue(0, 100) / 100.f * 1 + 0.5;
    float x = log10(globalTimer/60.f);
    if (x>1.0f) speed*=x;
    Asteroid *asteroid = malloc(sizeof(Asteroid));

    *asteroid = (Asteroid){.pos = {asteroidOffset * sin(rotation), asteroidOffset * -cos(rotation)},
                           .initialMesh = {{0*asteroidSize, 1*asteroidSize},
                                           {-0.9511*asteroidSize, 0.3090*asteroidSize},
                                           {-0.5878*asteroidSize, -0.809*asteroidSize},
                                           {0.5878*asteroidSize, -0.809*asteroidSize},
                                           {0.9511*asteroidSize, 0.309*asteroidSize}},
                           .direction = rotation + GetRandomValue(0, 200) / 200.f - 0.2,
        .rotationSpeed = GetRandomValue(0,100)/50000.f,
        .rotation = rotation,
        .size = GetRandomValue(0,100)/200.f + 1.f,
                           .speed = speed,
                           .UpdateMesh = AsteroidUpdateMesh_impl};

    bool foundSpace = false;
    for (int i = 0; i < asteroidsCnt; ++i) {
        if (asteroids[i] == 0) {
            asteroids[i] = asteroid;
            foundSpace = true;
            break;
        }
    }

    if (!foundSpace) {
        asteroids[asteroidsCnt++] = asteroid;
    }
}

void DrawAsteroids() {
    for (int i = 0; i <= asteroidsCnt; ++i) {
        if (asteroids[i] != 0) {
            Vector2 mesh[5];
            for (int j = 0; j < 5; ++j)
                mesh[j] = MyGetWorldToScreen2D(asteroids[i]->mesh[j], camera);
            DrawTriangle(mesh[0], mesh[1], mesh[2], BLACK);
            DrawTriangle(mesh[0], mesh[2], mesh[3], BLACK);
            DrawTriangle(mesh[0], mesh[3], mesh[4], BLACK);
        }
    }
}

// =============================== SAT collision system BEGIN ===============================
float dot(Vector2 a, Vector2 b) {
    return a.x * b.x + a.y * b.y;
}
// https://dyn4j.org/2010/01/sat/
bool CheckCollisionA(Vector2 *a, int n, Vector2 *b, int m) {
    for (int i = 0; i < n; ++i) {
        // we get the edge
        Vector2 edge = i + 1 == n ? (Vector2){a[i].x - a[0].x, a[i].y - a[0].y}
                                  : (Vector2){a[i].x - a[i + 1].x, a[i].y - a[i + 1].y};
        float length = sqrt(edge.x * edge.x + edge.y * edge.y);
        // normalize it and swap the coordinates
        edge = (Vector2){-edge.y / length, edge.x / length};

        float mina = dot(edge, a[0]);
        float maxa = mina;

        // trivial checks
        for (int j = 0; j < n; ++j) {
            float p = dot(edge, a[j]);
            if (p < mina)
                mina = p;
            else if (p > maxa)
                maxa = p;
        }

        float minb = dot(edge, b[0]);
        float maxb = minb;
        for (int j = 0; j < m; ++j) {
            float p = dot(edge, b[j]);
            if (p < minb)
                minb = p;
            else if (p > maxb)
                maxb = p;
        }
        if (mina < minb && maxa < minb)
            return false;
        if (minb < mina && maxb < mina)
            return false;
    }
    return true;
}

bool CheckCollision(Vector2 *a, int n, Vector2 *b, int m) {
    return CheckCollisionA(a, n, b, m) || CheckCollisionA(b, m, a, n);
}

void CollisionPlayer() {
    for (int i = 0; i < asteroidsCnt; ++i) {
        if (asteroids[i] != 0) {
            if (CheckCollision(player.mesh, 3, asteroids[i]->mesh, 5)) {
                alive = false;
            }
        }
    }
}

void CollisionOneLaser(int k) {
    for (int i = 0; i < asteroidsCnt; ++i) {
        if (asteroids[i] != 0) {
            if (CheckCollision(lasers[k]->mesh, 4, asteroids[i]->mesh, 5)) {
                FreeLaser(k);
                FreeAsteroid(i);
                score++;
                // DrawText(TextFormat("Collision Laser"), 10, 150, 20, DARKGRAY);
                return;
            }
        }
    }
}

void CollisionLasers() {
    for (int i = 0; i <= lasersCnt; ++i) {
        if (lasers[i] != 0) {
            CollisionOneLaser(i);
        }
    }
}
int main() {
    SetConfigFlags(FLAG_WINDOW_UNFOCUSED);
    SetRandomSeed(131);

    InitWindow(screenWidth, screenHeight, "Space Battle with Rocks!");
    SetTargetFPS(60);

    SetWindowPosition(0, 0);

    while (!WindowShouldClose()) {
        if (alive == false && IsKeyDown(KEY_R)) {
            alive = true;
            globalTimer = 0;
            timerLaser = 0;
            for(int i = 0; i < asteroidsCnt; ++i)
                if(asteroids[i]!=0)
                    FreeAsteroid(i);
            asteroidsCnt = 0;
            for(int i=0; i< lasersCnt; ++i)
                if( lasers[i] != 0)
                    FreeLaser(i);
            lasersCnt=0;
            score = 0;
        }
        if(alive == false){
            BeginDrawing();
            DrawText(TextFormat("You LOST!"), screenWidth/2.f-150, screenHeight/2.f-30, 60, BLACK);
            DrawText(TextFormat("Press R to restart!"), screenWidth/2.f-50, screenHeight/2.f+30, 10, DARKGRAY);
            EndDrawing();
            continue;
        }

        // Update
        globalTimer++;

        if (globalTimer% 15 == 0) {
            SpawnAsteroid();
        }

        if (IsKeyDown(KEY_SPACE) && globalTimer-timerLaser>= laserDelay) {
            SpwanLaser();
            timerLaser =globalTimer;
        }

        if (IsKeyDown(KEY_Q)) {
            player.rotation += 0.1;
        }
        if (IsKeyDown(KEY_E)) {
            player.rotation -= 0.1;
        }
        if (IsKeyDown(KEY_K)) {
            camera.offset.y -= 1;
        }
        if (IsKeyDown(KEY_J)) {
            camera.offset.y += 1;
        }

        if (IsKeyDown(KEY_W)) {
            player.pos.y += 10 * cos(player.rotation);
            player.pos.x += 10 * -sin(player.rotation);
        }
        if (IsKeyDown(KEY_S)) {
            player.pos.y -= 10 / 2.f * cos(player.rotation);
            player.pos.x -= 10 / 2.f * -sin(player.rotation);
        }
        if (IsKeyDown(KEY_A)) {
            player.pos.y -= 10 / 2.f * sin(player.rotation);
            player.pos.x -= 10 / 2.f * cos(player.rotation);
            //     player.pos.x -= 10;
        }
        if (IsKeyDown(KEY_D)) {
            player.pos.y += 10 / 2.f * sin(player.rotation);
            player.pos.x += 10 / 2.f * cos(player.rotation);
            //     player.pos.x += 10;
        }
        if(player.pos.x < -screenWidth/2.0) player.pos.x = -screenWidth/2.0;
        if(player.pos.x > screenWidth/2.0) player.pos.x = screenWidth/2.0;
        if(player.pos.y < -screenHeight/2.0) player.pos.y = -screenHeight/2.0;
        if(player.pos.y > screenHeight/2.0) player.pos.y = screenHeight/2.0;

        player.UpdateMesh(&player);
        UpdateLasers();
        UpdateAsteroids();

        CollisionPlayer();
        CollisionLasers();

        // Draw
        BeginDrawing();
        DrawLasers();
        DrawAsteroids();

        DrawPlayer();
        DrawText(TextFormat("Score %d", score), 10, screenHeight-25, 20, DARKGRAY);

        ClearBackground(RAYWHITE);

        EndDrawing();
    }

    CloseWindow();

    return 0;
}
