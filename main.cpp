#include <GL/freeglut.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <sstream>
#include <string>
#include <vector>

// Subway Surfers 3D - an original, asset-free endless runner made with
// C++ and OpenGL/FreeGLUT. No original Subway Surfers assets are included.

namespace {
const int WINDOW_WIDTH = 1100;
const int WINDOW_HEIGHT = 720;
const float LANE_SPACING = 2.4f;
const float PLAYER_Z = 2.0f;
const float TRACK_END_Z = -85.0f;
const float PI = 3.14159265358979323846f;

enum class GameState { Menu, Playing, Paused, GameOver };
enum class ObjectType { Barrier, Train, Overhead, Coin };

struct WorldObject {
    ObjectType type;
    int lane;
    float z;
    bool active;
};

GameState state = GameState::Menu;
std::vector<WorldObject> objects;

int playerLane = 1;
float playerY = 0.0f;
float jumpVelocity = 0.0f;
float slideTime = 0.0f;
float worldSpeed = 0.30f;
float roadOffset = 0.0f;
float spawnClock = 0.0f;
float elapsedTime = 0.0f;
int score = 0;
int coins = 0;
int bestScore = 0;
bool jumping = false;
bool sliding = false;
bool showHelp = true;

float laneX(int lane) {
    return (static_cast<float>(lane) - 1.0f) * LANE_SPACING;
}

void drawText(float x, float y, const std::string& value,
              void* font = GLUT_BITMAP_HELVETICA_18) {
    glRasterPos2f(x, y);
    for (char c : value) {
        glutBitmapCharacter(font, c);
    }
}

void drawBox(float x, float y, float z,
             float sx, float sy, float sz,
             float r, float g, float b) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(sx, sy, sz);
    glColor3f(r, g, b);
    glutSolidCube(1.0);
    glPopMatrix();
}

void drawGround() {
    // Grass and the three concrete track beds.
    drawBox(0.0f, -0.48f, -37.0f, 34.0f, 0.35f, 100.0f,
            0.12f, 0.36f, 0.19f);

    for (int lane = 0; lane < 3; ++lane) {
        const float x = laneX(lane);
        drawBox(x, -0.27f, -37.0f, 2.05f, 0.16f, 100.0f,
                0.25f, 0.25f, 0.28f);

        // Rails.
        drawBox(x - 0.78f, -0.12f, -37.0f, 0.10f, 0.16f, 100.0f,
                0.68f, 0.70f, 0.74f);
        drawBox(x + 0.78f, -0.12f, -37.0f, 0.10f, 0.16f, 100.0f,
                0.68f, 0.70f, 0.74f);

        // Repeating sleepers moving toward the player.
        for (int i = 0; i < 25; ++i) {
            float z = -84.0f + static_cast<float>(i) * 4.0f + roadOffset;
            if (z > 12.0f) z -= 100.0f;
            drawBox(x, -0.13f, z, 1.85f, 0.10f, 0.22f,
                    0.42f, 0.25f, 0.13f);
        }
    }
}

void drawEnvironment() {
    // Low-poly buildings and platform lamps alongside the tracks.
    for (int i = 0; i < 12; ++i) {
        float z = -78.0f + i * 8.0f;
        float h1 = 5.0f + (i % 3) * 1.5f;
        float h2 = 6.0f + ((i + 1) % 3) * 1.3f;

        drawBox(-8.0f, h1 * 0.5f - 0.2f, z, 3.2f, h1, 5.0f,
                0.28f, 0.40f, 0.58f);
        drawBox(8.0f, h2 * 0.5f - 0.2f, z - 2.0f, 3.2f, h2, 5.0f,
                0.48f, 0.38f, 0.30f);

        // Bright windows on the visible faces.
        for (int row = 0; row < 3; ++row) {
            drawBox(-6.35f, 1.0f + row * 1.5f, z - 2.53f,
                    0.28f, 0.55f, 0.04f, 1.0f, 0.82f, 0.35f);
            drawBox(6.35f, 1.0f + row * 1.5f, z - 4.53f,
                    0.28f, 0.55f, 0.04f, 1.0f, 0.82f, 0.35f);
        }

        // Lamp posts.
        drawBox(-5.2f, 1.65f, z, 0.12f, 3.3f, 0.12f,
                0.18f, 0.18f, 0.20f);
        drawBox(5.2f, 1.65f, z, 0.12f, 3.3f, 0.12f,
                0.18f, 0.18f, 0.20f);
        drawBox(-5.2f, 3.35f, z, 0.9f, 0.12f, 0.35f,
                1.0f, 0.86f, 0.35f);
        drawBox(5.2f, 3.35f, z, 0.9f, 0.12f, 0.35f,
                1.0f, 0.86f, 0.35f);
    }
}

void drawPlayer() {
    glPushMatrix();
    glTranslatef(laneX(playerLane), playerY, PLAYER_Z);

    if (sliding) {
        glTranslatef(0.0f, 0.05f, 0.0f);
        glScalef(1.0f, 0.48f, 1.15f);
    }

    // Original simple runner character: blue jacket, dark trousers, skin-tone head.
    drawBox(0.0f, 1.00f, 0.0f, 0.72f, 1.00f, 0.48f,
            0.06f, 0.30f, 0.95f);
    drawBox(0.0f, 1.72f, 0.0f, 0.48f, 0.48f, 0.45f,
            0.95f, 0.68f, 0.46f);
    drawBox(-0.43f, 1.03f, 0.0f, 0.20f, 0.78f, 0.22f,
            0.95f, 0.68f, 0.46f);
    drawBox(0.43f, 1.03f, 0.0f, 0.20f, 0.78f, 0.22f,
            0.95f, 0.68f, 0.46f);
    drawBox(-0.19f, 0.28f, 0.0f, 0.23f, 0.55f, 0.27f,
            0.12f, 0.12f, 0.20f);
    drawBox(0.19f, 0.28f, 0.0f, 0.23f, 0.55f, 0.27f,
            0.12f, 0.12f, 0.20f);

    // Small red cap.
    drawBox(0.0f, 2.00f, 0.0f, 0.53f, 0.12f, 0.50f,
            0.85f, 0.08f, 0.08f);
    glPopMatrix();
}

void drawTrain(float x, float z) {
    drawBox(x, 1.55f, z, 1.85f, 3.10f, 5.0f,
            0.78f, 0.12f, 0.10f);
    drawBox(x, 2.05f, z + 2.53f, 1.42f, 0.90f, 0.08f,
            0.10f, 0.65f, 0.88f);
    drawBox(x, 0.43f, z + 2.56f, 1.55f, 0.32f, 0.10f,
            0.12f, 0.12f, 0.14f);
    drawBox(x - 0.55f, 1.05f, z + 2.58f, 0.22f, 0.18f, 0.08f,
            1.0f, 0.85f, 0.25f);
    drawBox(x + 0.55f, 1.05f, z + 2.58f, 0.22f, 0.18f, 0.08f,
            1.0f, 0.85f, 0.25f);
}

void drawBarrier(float x, float z) {
    drawBox(x, 0.55f, z, 1.45f, 1.05f, 0.55f,
            0.95f, 0.62f, 0.06f);
    drawBox(x, 1.10f, z, 1.55f, 0.14f, 0.62f,
            0.85f, 0.08f, 0.06f);
}

void drawOverhead(float x, float z) {
    // Low overhead beam: slide under it.
    drawBox(x, 1.60f, z, 1.65f, 0.32f, 0.55f,
            0.12f, 0.75f, 0.82f);
    drawBox(x - 0.70f, 0.85f, z, 0.12f, 1.55f, 0.14f,
            0.12f, 0.12f, 0.16f);
    drawBox(x + 0.70f, 0.85f, z, 0.12f, 1.55f, 0.14f,
            0.12f, 0.12f, 0.16f);
}

void drawCoin(float x, float z) {
    glPushMatrix();
    glTranslatef(x, 1.15f, z);
    glRotatef(static_cast<float>(glutGet(GLUT_ELAPSED_TIME)) * 0.18f,
              0.0f, 1.0f, 0.0f);
    glColor3f(1.0f, 0.82f, 0.05f);
    glutSolidTorus(0.075, 0.32, 12, 24);
    glPopMatrix();
}

void drawObjects() {
    for (const WorldObject& obj : objects) {
        if (!obj.active) continue;
        const float x = laneX(obj.lane);
        switch (obj.type) {
            case ObjectType::Barrier: drawBarrier(x, obj.z); break;
            case ObjectType::Train: drawTrain(x, obj.z); break;
            case ObjectType::Overhead: drawOverhead(x, obj.z); break;
            case ObjectType::Coin: drawCoin(x, obj.z); break;
        }
    }
}

void drawOverlayText(float x, float y, const std::string& value,
                     void* font = GLUT_BITMAP_HELVETICA_18) {
    drawText(x, y, value, font);
}

void drawHUD() {
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, WINDOW_WIDTH, 0, WINDOW_HEIGHT);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);

    glColor3f(1.0f, 1.0f, 1.0f);
    std::ostringstream line;
    line << "SCORE: " << score;
    drawOverlayText(25, WINDOW_HEIGHT - 38, line.str());
    line.str(""); line.clear();
    line << "COINS: " << coins;
    drawOverlayText(25, WINDOW_HEIGHT - 65, line.str());
    line.str(""); line.clear();
    line << "BEST: " << bestScore;
    drawOverlayText(25, WINDOW_HEIGHT - 92, line.str());

    if (showHelp && state == GameState::Playing) {
        drawOverlayText(25, 24,
            "A/D or arrows: move   SPACE/UP: jump   S/DOWN: slide   P: pause");
        drawOverlayText(25, 48,
            "Mouse: click left/right screen edges to change lane; center to jump; right-click to slide");
    }

    if (state == GameState::Menu) {
        glColor3f(1.0f, 0.88f, 0.20f);
        drawOverlayText(385, 465, "SUBWAY RUNNER 3D",
                        GLUT_BITMAP_TIMES_ROMAN_24);
        glColor3f(1, 1, 1);
        drawOverlayText(380, 420, "An OpenGL / FreeGLUT endless runner");
        drawOverlayText(380, 365, "Press ENTER or click to start");
        drawOverlayText(380, 325, "A/D: move   SPACE: jump   S: slide");
        drawOverlayText(380, 290, "P: pause   R: restart   ESC: quit");
    } else if (state == GameState::Paused) {
        glColor3f(1.0f, 0.9f, 0.2f);
        drawOverlayText(490, 375, "PAUSED", GLUT_BITMAP_TIMES_ROMAN_24);
        glColor3f(1, 1, 1);
        drawOverlayText(420, 340, "Press P to continue");
    } else if (state == GameState::GameOver) {
        glColor3f(1.0f, 0.18f, 0.12f);
        drawOverlayText(465, 400, "GAME OVER",
                        GLUT_BITMAP_TIMES_ROMAN_24);
        glColor3f(1, 1, 1);
        line.str(""); line.clear();
        line << "Final score: " << score << "    Coins: " << coins;
        drawOverlayText(425, 360, line.str());
        drawOverlayText(400, 325, "Press R or click to play again");
    }

    glEnable(GL_DEPTH_TEST);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

void resetGame() {
    objects.clear();
    playerLane = 1;
    playerY = 0.0f;
    jumpVelocity = 0.0f;
    slideTime = 0.0f;
    worldSpeed = 0.30f;
    roadOffset = 0.0f;
    spawnClock = 0.0f;
    elapsedTime = 0.0f;
    score = 0;
    coins = 0;
    jumping = false;
    sliding = false;
    state = GameState::Playing;
}

void spawnObject() {
    // Keep the object count bounded and create a fair, readable obstacle pattern.
    if (objects.size() > 35) return;

    WorldObject obj;
    obj.lane = std::rand() % 3;
    obj.z = TRACK_END_Z;
    obj.active = true;

    const int roll = std::rand() % 10;
    if (roll <= 2) obj.type = ObjectType::Coin;
    else if (roll <= 5) obj.type = ObjectType::Barrier;
    else if (roll <= 7) obj.type = ObjectType::Train;
    else obj.type = ObjectType::Overhead;

    objects.push_back(obj);
}

void updateGame(float dt) {
    elapsedTime += dt;
    score += static_cast<int>(dt * 30.0f);
    worldSpeed = std::min(0.68f, 0.30f + elapsedTime * 0.006f);
    roadOffset += worldSpeed;
    if (roadOffset >= 4.0f) roadOffset -= 4.0f;

    if (jumping) {
        playerY += jumpVelocity;
        jumpVelocity -= 1.05f * dt;
        if (playerY <= 0.0f) {
            playerY = 0.0f;
            jumpVelocity = 0.0f;
            jumping = false;
        }
    }

    if (sliding) {
        slideTime -= dt;
        if (slideTime <= 0.0f) {
            sliding = false;
            slideTime = 0.0f;
        }
    }

    spawnClock += dt;
    const float spawnInterval = std::max(0.72f, 1.25f - elapsedTime * 0.003f);
    if (spawnClock >= spawnInterval) {
        spawnObject();
        spawnClock = 0.0f;
    }

    for (WorldObject& obj : objects) {
        if (!obj.active) continue;
        obj.z += worldSpeed * 13.0f * dt;

        // Collision window around the player's position.
        if (obj.lane == playerLane &&
            obj.z > PLAYER_Z - 1.0f && obj.z < PLAYER_Z + 0.8f) {
            if (obj.type == ObjectType::Coin) {
                ++coins;
                score += 50;
                obj.active = false;
            } else if (obj.type == ObjectType::Barrier) {
                if (!jumping || playerY < 0.72f) state = GameState::GameOver;
                obj.active = false;
            } else if (obj.type == ObjectType::Train) {
                state = GameState::GameOver;
                obj.active = false;
            } else if (obj.type == ObjectType::Overhead) {
                if (!sliding) state = GameState::GameOver;
                obj.active = false;
            }
        }

        if (obj.z > 9.0f) obj.active = false;
    }

    objects.erase(
        std::remove_if(objects.begin(), objects.end(),
            [](const WorldObject& obj) { return !obj.active; }),
        objects.end());

    if (state == GameState::GameOver) {
        bestScore = std::max(bestScore, score);
    }
}

void timer(int value) {
    static int previousTime = 0;
    const int now = glutGet(GLUT_ELAPSED_TIME);
    float dt = (now - previousTime) / 1000.0f;
    previousTime = now;
    dt = std::min(dt, 0.05f);

    if (state == GameState::Playing) updateGame(dt);

    glutPostRedisplay();
    glutTimerFunc(16, timer, 0);
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    gluLookAt(0.0, 5.2, 10.5,
              0.0, 1.1, -13.0,
              0.0, 1.0, 0.0);

    drawGround();
    drawEnvironment();
    drawObjects();
    drawPlayer();
    drawHUD();

    glutSwapBuffers();
}

void startOrResume() {
    if (state == GameState::Menu || state == GameState::GameOver) {
        resetGame();
    } else if (state == GameState::Paused) {
        state = GameState::Playing;
    }
}

void keyboard(unsigned char key, int, int) {
    if (key == 27) std::exit(0);

    if (state == GameState::Menu) {
        if (key == 13 || key == ' ') startOrResume();
        return;
    }
    if (state == GameState::GameOver) {
        if (key == 'r' || key == 'R' || key == 13) startOrResume();
        return;
    }

    if (key == 'p' || key == 'P') {
        state = (state == GameState::Paused)
            ? GameState::Playing : GameState::Paused;
        return;
    }
    if (key == 'r' || key == 'R') {
        resetGame();
        return;
    }
    if (state != GameState::Playing) return;

    if (key == 'a' || key == 'A') playerLane = std::max(0, playerLane - 1);
    if (key == 'd' || key == 'D') playerLane = std::min(2, playerLane + 1);
    if ((key == 'w' || key == 'W' || key == ' ') && !jumping && !sliding) {
        jumping = true;
        jumpVelocity = 5.2f;
    }
    if ((key == 's' || key == 'S') && !jumping && !sliding) {
        sliding = true;
        slideTime = 0.75f;
    }
}

void specialKeys(int key, int, int) {
    if (state != GameState::Playing) return;
    if (key == GLUT_KEY_LEFT) playerLane = std::max(0, playerLane - 1);
    if (key == GLUT_KEY_RIGHT) playerLane = std::min(2, playerLane + 1);
    if ((key == GLUT_KEY_UP) && !jumping && !sliding) {
        jumping = true;
        jumpVelocity = 5.2f;
    }
    if (key == GLUT_KEY_DOWN && !jumping && !sliding) {
        sliding = true;
        slideTime = 0.75f;
    }
}

void mouse(int button, int buttonState, int x, int y) {
    if (buttonState != GLUT_DOWN) return;

    if (button == GLUT_MIDDLE_BUTTON) {
        if (state == GameState::Playing) state = GameState::Paused;
        else if (state == GameState::Paused) state = GameState::Playing;
        return;
    }

    if (state == GameState::Menu || state == GameState::GameOver) {
        if (button == GLUT_LEFT_BUTTON) startOrResume();
        return;
    }
    if (state != GameState::Playing) return;

    if (button == GLUT_RIGHT_BUTTON) {
        if (!jumping && !sliding) {
            sliding = true;
            slideTime = 0.75f;
        }
        return;
    }

    if (button == GLUT_LEFT_BUTTON) {
        const int width = glutGet(GLUT_WINDOW_WIDTH);
        if (x < width / 3) {
            playerLane = std::max(0, playerLane - 1);
        } else if (x > 2 * width / 3) {
            playerLane = std::min(2, playerLane + 1);
        } else if (!jumping && !sliding) {
            jumping = true;
            jumpVelocity = 5.2f;
        }
    }
}

void reshape(int width, int height) {
    if (height <= 0) height = 1;
    glViewport(0, 0, width, height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(62.0, static_cast<double>(width) / height, 0.1, 180.0);
    glMatrixMode(GL_MODELVIEW);
}

void initialize() {
    glClearColor(0.48f, 0.72f, 0.94f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_COLOR_MATERIAL);
    glShadeModel(GL_SMOOTH);
    glDisable(GL_CULL_FACE);
}

} // namespace

int main(int argc, char** argv) {
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(WINDOW_WIDTH, WINDOW_HEIGHT);
    glutInitWindowPosition(80, 40);
    glutCreateWindow("Subway Runner 3D | C++ OpenGL FreeGLUT");

    initialize();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(specialKeys);
    glutMouseFunc(mouse);
    glutTimerFunc(16, timer, 0);

    glutMainLoop();
    return 0;
}
