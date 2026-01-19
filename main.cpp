#include <windows.h>
#include <GL/glut.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include <mmsystem.h>
#pragma comment(lib, "winmm.lib")


int windowWidth = 800;
int windowHeight = 600;

/* Game states */
enum GameState { MENU, PLAYING, PAUSED, GAME_OVER };
enum GameState currentState = MENU;
int currentLevel = 1;
int menuSelection = 0;

/* Player car properties */
float playerX = 0.0f;
float playerY = -0.7f;
float jumpY = 0.0f;
float jumpVelocity = 0.0f;
int isJumping = 0;
int isBraking = 0;
float playerSpeed = 1.0f;

/* Shield properties */
int hasShield = 0;
float shieldTimer = 0.0f;
float shieldPulse = 0.0f;


enum EnemyType { NORMAL_CAR, FAST_CAR, TRUCK, BIKE };

typedef struct {
    float x, y;
    int active;
    int passed;
    enum EnemyType type;
    float speed;
    float width, height;
} Car;

/* Power-up types */
enum PowerUpType { SPEED_BOOST, SHIELD, SCORE_MULTIPLIER };

typedef struct {
    float x, y;
    int active;
    enum PowerUpType type;
} PowerUp;

/* Particle types */
enum ParticleType { DUST, SMOKE, SPARK };

typedef struct {
    float x, y;
    float vx, vy;
    float size;
    float alpha;
    float lifetime;
    int active;
    enum ParticleType type;
} Particle;

#define MAX_CARS 8
#define MAX_PARTICLES 100
#define MAX_POWERUPS 3

Car enemyCars[MAX_CARS];
Particle particles[MAX_PARTICLES];
PowerUp powerUps[MAX_POWERUPS];

float baseEnemySpeed = 0.02f;
int score = 0;
int highScore = 0;
float scoreMultiplier = 1.0f;
float multiplierTimer = 0.0f;

/* Lane positions */
float lanes[5] = {-0.5f, -0.25f, 0.0f, 0.25f, 0.5f};
int currentLane = 2;

/* Audio control */
int soundEnabled = 1;
int musicEnabled = 1;

/* Function declarations */
void initGame();
void initCars();
void spawnEnemyCar();
void drawCar(float x, float y, float w, float h, float r, float g, float b);
void drawTruck(float x, float y, float w, float h);
void drawBike(float x, float y);
void drawRoad();
void drawShield(float x, float y);
void drawPowerUp(float x, float y, enum PowerUpType type);
int checkCollision(float x1, float y1, float w1, float h1, float x2, float y2, float w2, float h2);
void drawText(const char* text, float x, float y);
void drawTextLarge(const char* text, float x, float y);
void display();
void update(int value);
void keyboard(unsigned char key, int x, int y);
void keyboardUp(unsigned char key, int x, int y);
void specialKeys(int key, int x, int y);
void init();
void initParticles();
void spawnParticles(float x, float y, enum ParticleType type, int count);
void updateParticles();
void drawParticles();
void playGameSound(const char* soundFile);
void playMusic(const char* musicFile);
void stopMusic();
void spawnPowerUp();
void updatePowerUps();
void drawPowerUps();
void activatePowerUp(enum PowerUpType type);
void drawMenu();
void drawPauseMenu();
void drawGameOver();
void drawHUD();
void resetSpeedBoost(int value);

/* Initialize game */
void initGame() {
    score = 0;
    currentLevel = 1;
    baseEnemySpeed = 0.02f;
    playerSpeed = 1.0f;
    scoreMultiplier = 1.0f;
    multiplierTimer = 0.0f;
    hasShield = 0;
    shieldTimer = 0.0f;
    playerX = lanes[currentLane = 2];
    jumpY = 0;
    isJumping = 0;
    isBraking = 0;
    initCars();
    initParticles();
    for (int i = 0; i < MAX_POWERUPS; i++) {
        powerUps[i].active = 0;
    }
    if (musicEnabled) {
        playMusic("Background.wav");
    }
}

/* Initialize enemy cars */
void initCars() {
    for (int i = 0; i < MAX_CARS; i++) {
        enemyCars[i].active = 0;
        enemyCars[i].passed = 0;
    }
}

/* Initialize particle system */
void initParticles() {
    for (int i = 0; i < MAX_PARTICLES; i++) {
        particles[i].active = 0;
    }
}

/* Play sound effect */
void playGameSound(const char* soundFile) {
    if (soundEnabled) {
        PlaySound(soundFile, NULL, SND_ASYNC | SND_FILENAME);
    }
}

/* Play background music */
void playMusic(const char* musicFile) {
    if (musicEnabled) {
        PlaySound(musicFile, NULL, SND_ASYNC | SND_FILENAME | SND_LOOP);
    }
}

/* Stop music */
void stopMusic() {
    PlaySound(NULL, NULL, 0);
}

/* Spawn particles */
void spawnParticles(float x, float y, enum ParticleType type, int count) {
    for (int i = 0; i < MAX_PARTICLES && count > 0; i++) {
        if (!particles[i].active) {
            particles[i].active = 1;
            particles[i].type = type;
            particles[i].x = x + ((rand() % 100) / 500.0f) - 0.1f;
            particles[i].y = y;

            switch(type) {
                case DUST:
                    particles[i].size = 0.02f + (rand() % 5) / 100.0f;
                    particles[i].vx = ((rand() % 100) / 1000.0f) - 0.05f;
                    particles[i].vy = 0.01f + (rand() % 10) / 1000.0f;
                    particles[i].alpha = 1.0f;
                    particles[i].lifetime = 1.0f;
                    break;
                case SMOKE:
                    particles[i].size = 0.03f + (rand() % 8) / 100.0f;
                    particles[i].vx = ((rand() % 100) / 1000.0f) - 0.05f;
                    particles[i].vy = 0.02f + (rand() % 15) / 1000.0f;
                    particles[i].alpha = 0.8f;
                    particles[i].lifetime = 1.5f;
                    break;
                case SPARK:
                    particles[i].size = 0.015f + (rand() % 3) / 100.0f;
                    particles[i].vx = ((rand() % 200) / 500.0f) - 0.2f;
                    particles[i].vy = ((rand() % 200) / 500.0f) - 0.1f;
                    particles[i].alpha = 1.0f;
                    particles[i].lifetime = 0.5f;
                    break;
            }
            count--;
        }
    }
}

/* Update particles */
void updateParticles() {
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (particles[i].active) {
            particles[i].x += particles[i].vx;
            particles[i].y += particles[i].vy;

            if (particles[i].type == DUST) {
                particles[i].alpha -= 0.02f;
            } else if (particles[i].type == SMOKE) {
                particles[i].alpha -= 0.015f;
                particles[i].size += 0.001f;
            } else if (particles[i].type == SPARK) {
                particles[i].alpha -= 0.05f;
                particles[i].vy += 0.003f;
            }

            if (particles[i].alpha <= 0.0f) {
                particles[i].active = 0;
            }
        }
    }
}

/* Draw particles */
void drawParticles() {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (particles[i].active) {
            float size = particles[i].size;

            if (particles[i].type == DUST) {
                glColor4f(0.8f, 0.7f, 0.5f, particles[i].alpha);
            } else if (particles[i].type == SMOKE) {
                glColor4f(0.3f, 0.3f, 0.3f, particles[i].alpha);
            } else if (particles[i].type == SPARK) {
                glColor4f(1.0f, 0.8f, 0.2f, particles[i].alpha);
            }

            glBegin(GL_POLYGON);
            glVertex2f(particles[i].x - size, particles[i].y - size);
            glVertex2f(particles[i].x + size, particles[i].y - size);
            glVertex2f(particles[i].x + size, particles[i].y + size);
            glVertex2f(particles[i].x - size, particles[i].y + size);
            glEnd();
        }
    }
    glDisable(GL_BLEND);
}

/* Reset speed boost callback */
void resetSpeedBoost(int value) {
    playerSpeed = 1.0f;
}

/* Spawn power-up */
void spawnPowerUp() {
    for (int i = 0; i < MAX_POWERUPS; i++) {
        if (!powerUps[i].active) {
            powerUps[i].x = lanes[rand() % 5];
            powerUps[i].y = 1.2f;
            powerUps[i].type = (enum PowerUpType)(rand() % 3);
            powerUps[i].active = 1;
            break;
        }
    }
}

/* Update power-ups */
void updatePowerUps() {
    for (int i = 0; i < MAX_POWERUPS; i++) {
        if (powerUps[i].active) {
            if (!isBraking) {
                powerUps[i].y -= baseEnemySpeed * playerSpeed;
            }

            if (fabs(powerUps[i].x - playerX) < 0.1f &&
                fabs(powerUps[i].y - playerY) < 0.15f) {
                activatePowerUp(powerUps[i].type);
                powerUps[i].active = 0;
                playGameSound("PowerUp.wav");
                spawnParticles(powerUps[i].x, powerUps[i].y, SPARK, 20);
            }

            if (powerUps[i].y < -1.2f) {
                powerUps[i].active = 0;
            }
        }
    }
}

/* Activate power-up */
void activatePowerUp(enum PowerUpType type) {
    switch(type) {
        case SPEED_BOOST:
            playerSpeed = 1.5f;
            glutTimerFunc(5000, resetSpeedBoost, 0);
            break;
        case SHIELD:
            hasShield = 1;
            shieldTimer = 10.0f;
            break;
        case SCORE_MULTIPLIER:
            scoreMultiplier = 2.0f;
            multiplierTimer = 8.0f;
            break;
    }
}

/* Draw power-up */
void drawPowerUp(float x, float y, enum PowerUpType type) {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    float pulse = sin(glutGet(GLUT_ELAPSED_TIME) * 0.01f) * 0.2f + 0.8f;

    if (type == SPEED_BOOST) {
        glColor4f(0.0f, 1.0f, 1.0f, pulse);
    } else if (type == SHIELD) {
        glColor4f(0.0f, 1.0f, 0.0f, pulse);
    } else {
        glColor4f(1.0f, 1.0f, 0.0f, pulse);
    }

    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(x, y);
    for (int i = 0; i <= 10; i++) {
        float angle = i * 3.14159f / 5.0f;
        float r = (i % 2 == 0) ? 0.05f : 0.025f;
        glVertex2f(x + r * cos(angle), y + r * sin(angle));
    }
    glEnd();

    glDisable(GL_BLEND);
}

/* Draw power-ups */
void drawPowerUps() {
    for (int i = 0; i < MAX_POWERUPS; i++) {
        if (powerUps[i].active) {
            drawPowerUp(powerUps[i].x, powerUps[i].y, powerUps[i].type);
        }
    }
}

/* Spawn new enemy car */
void spawnEnemyCar() {
    for (int i = 0; i < MAX_CARS; i++) {
        if (enemyCars[i].active == 0) {
            enemyCars[i].x = lanes[rand() % 5];
            enemyCars[i].y = 1.2f;
            enemyCars[i].active = 1;
            enemyCars[i].passed = 0;

            int typeRand = rand() % 100;
            if (currentLevel >= 3 && typeRand < 15) {
                enemyCars[i].type = BIKE;
                enemyCars[i].speed = baseEnemySpeed * 1.8f;
                enemyCars[i].width = 0.04f;
                enemyCars[i].height = 0.06f;
            } else if (currentLevel >= 2 && typeRand < 35) {
                enemyCars[i].type = FAST_CAR;
                enemyCars[i].speed = baseEnemySpeed * 1.4f;
                enemyCars[i].width = 0.06f;
                enemyCars[i].height = 0.08f;
            } else if (typeRand < 50) {
                enemyCars[i].type = TRUCK;
                enemyCars[i].speed = baseEnemySpeed * 0.7f;
                enemyCars[i].width = 0.08f;
                enemyCars[i].height = 0.12f;
            } else {
                enemyCars[i].type = NORMAL_CAR;
                enemyCars[i].speed = baseEnemySpeed;
                enemyCars[i].width = 0.06f;
                enemyCars[i].height = 0.08f;
            }
            break;
        }
    }
}

/* Draw shield */
void drawShield(float x, float y) {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    shieldPulse += 0.1f;
    float alpha = 0.3f + sin(shieldPulse) * 0.2f;

    glColor4f(0.0f, 0.8f, 1.0f, alpha);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(x, y);
    for (int i = 0; i <= 20; i++) {
        float angle = i * 2.0f * 3.14159f / 20.0f;
        glVertex2f(x + 0.12f * cos(angle), y + 0.15f * sin(angle));
    }
    glEnd();

    glDisable(GL_BLEND);
}

/* Draw car */
void drawCar(float x, float y, float w, float h, float r, float g, float b) {
    glColor3f(r, g, b);
    glBegin(GL_POLYGON);
    glVertex2f(x - w, y - h);
    glVertex2f(x + w, y - h);
    glVertex2f(x + w, y + h);
    glVertex2f(x - w, y + h);
    glEnd();

    glColor3f(r * 0.7f, g * 0.7f, b * 0.7f);
    glBegin(GL_POLYGON);
    glVertex2f(x - w * 0.7f, y + h * 0.2f);
    glVertex2f(x + w * 0.7f, y + h * 0.2f);
    glVertex2f(x + w * 0.7f, y + h);
    glVertex2f(x - w * 0.7f, y + h);
    glEnd();
}

/* Draw truck */
void drawTruck(float x, float y, float w, float h) {
    glColor3f(0.6f, 0.3f, 0.0f);
    glBegin(GL_POLYGON);
    glVertex2f(x - w, y - h * 0.8f);
    glVertex2f(x + w, y - h * 0.8f);
    glVertex2f(x + w, y + h * 0.5f);
    glVertex2f(x - w, y + h * 0.5f);
    glEnd();

    glColor3f(0.8f, 0.2f, 0.0f);
    glBegin(GL_POLYGON);
    glVertex2f(x - w * 0.8f, y + h * 0.5f);
    glVertex2f(x + w * 0.8f, y + h * 0.5f);
    glVertex2f(x + w * 0.8f, y + h);
    glVertex2f(x - w * 0.8f, y + h);
    glEnd();
}

/* Draw bike */
void drawBike(float x, float y) {
    glColor3f(0.0f, 0.0f, 0.0f);
    glBegin(GL_POLYGON);
    glVertex2f(x - 0.02f, y - 0.03f);
    glVertex2f(x + 0.02f, y - 0.03f);
    glVertex2f(x + 0.02f, y + 0.03f);
    glVertex2f(x - 0.02f, y + 0.03f);
    glEnd();

    glColor3f(0.0f, 0.0f, 1.0f);
    glBegin(GL_POLYGON);
    glVertex2f(x - 0.01f, y + 0.03f);
    glVertex2f(x + 0.01f, y + 0.03f);
    glVertex2f(x + 0.01f, y + 0.06f);
    glVertex2f(x - 0.01f, y + 0.06f);
    glEnd();
}

/* Draw road */
void drawRoad() {
    glColor3f(0.1f, 0.1f, 0.1f);
    glBegin(GL_POLYGON);
    glVertex2f(-0.6f, -1.0f);
    glVertex2f(0.6f, -1.0f);
    glVertex2f(0.6f, 1.0f);
    glVertex2f(-0.6f, 1.0f);
    glEnd();

    glColor3f(1.0f, 1.0f, 1.0f);
    for (float y = -1.0f; y < 1.0f; y += 0.2f) {
        glBegin(GL_POLYGON);
        glVertex2f(-0.02f, y);
        glVertex2f(0.02f, y);
        glVertex2f(0.02f, y + 0.1f);
        glVertex2f(-0.02f, y + 0.1f);
        glEnd();
    }
}

/* Draw HUD */
void drawHUD() {
    char buffer[50];
    sprintf(buffer, "Score: %d  High Score: %d", score, highScore);
    drawText(buffer, -0.95f, 0.9f);
}

/* Draw text */
void drawText(const char* text, float x, float y) {
    glColor3f(1, 1, 1);
    glRasterPos2f(x, y);
    for (const char* c = text; *c != '\0'; c++) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
    }
}

/* Draw large text */
void drawTextLarge(const char* text, float x, float y) {
    glColor3f(1, 1, 1);
    glRasterPos2f(x, y);
    for (const char* c = text; *c != '\0'; c++) {
        glutBitmapCharacter(GLUT_BITMAP_TIMES_ROMAN_24, *c);
    }
}

/* Check collision */
int checkCollision(float x1, float y1, float w1, float h1,
                   float x2, float y2, float w2, float h2) {
    return fabs(x1 - x2) * 2 < (w1 + w2) &&
           fabs(y1 - y2) * 2 < (h1 + h2);
}

/* Display callback */
void display() {
    glClear(GL_COLOR_BUFFER_BIT);

    if (currentState == MENU) {
        drawMenu();
    } else if (currentState == PAUSED) {
        drawRoad();
        for (int i = 0; i < MAX_CARS; i++) {
            if (enemyCars[i].active) {
                if (enemyCars[i].type == TRUCK) {
                    drawTruck(enemyCars[i].x, enemyCars[i].y, enemyCars[i].width, enemyCars[i].height);
                } else if (enemyCars[i].type == BIKE) {
                    drawBike(enemyCars[i].x, enemyCars[i].y);
                } else if (enemyCars[i].type == FAST_CAR) {
                    drawCar(enemyCars[i].x, enemyCars[i].y, enemyCars[i].width, enemyCars[i].height, 1.0f, 0.5f, 0.0f);
                } else {
                    drawCar(enemyCars[i].x, enemyCars[i].y, enemyCars[i].width, enemyCars[i].height, 1.0f, 0.0f, 0.0f);
                }
            }
        }
        drawPowerUps();
        drawParticles();
        if (hasShield) drawShield(playerX, playerY + jumpY);
        if (isJumping)
            drawCar(playerX, playerY + jumpY, 0.06f, 0.08f, 0.0f, 0.4f, 1.0f);
        else if (isBraking)
            drawCar(playerX, playerY, 0.06f, 0.08f, 1.0f, 0.5f, 0.0f);
        else
            drawCar(playerX, playerY, 0.06f, 0.08f, 0.0f, 0.8f, 0.0f);
        drawHUD();
        drawPauseMenu();
    } else if (currentState == PLAYING) {
        drawRoad();
        for (int i = 0; i < MAX_CARS; i++) {
            if (enemyCars[i].active) {
                if (enemyCars[i].type == TRUCK) {
                    drawTruck(enemyCars[i].x, enemyCars[i].y, enemyCars[i].width, enemyCars[i].height);
                } else if (enemyCars[i].type == BIKE) {
                    drawBike(enemyCars[i].x, enemyCars[i].y);
                } else if (enemyCars[i].type == FAST_CAR) {
                    drawCar(enemyCars[i].x, enemyCars[i].y, enemyCars[i].width, enemyCars[i].height, 1.0f, 0.5f, 0.0f);
                } else {
                    drawCar(enemyCars[i].x, enemyCars[i].y, enemyCars[i].width, enemyCars[i].height, 1.0f, 0.0f, 0.0f);
                }
            }
        }
        drawPowerUps();
        drawParticles();
        if (hasShield) drawShield(playerX, playerY + jumpY);
        if (isJumping)
            drawCar(playerX, playerY + jumpY, 0.06f, 0.08f, 0.0f, 0.4f, 1.0f);
        else if (isBraking)
            drawCar(playerX, playerY, 0.06f, 0.08f, 1.0f, 0.5f, 0.0f);
        else
            drawCar(playerX, playerY, 0.06f, 0.08f, 0.0f, 0.8f, 0.0f);
        drawHUD();
    } else if (currentState == GAME_OVER) {
        drawGameOver();
    }

    glutSwapBuffers();
}

/* Update callback */
void update(int value) {
    if (currentState == PLAYING) {
        /* Update enemy cars */
        for (int i = 0; i < MAX_CARS; i++) {
            if (enemyCars[i].active) {
                enemyCars[i].y -= enemyCars[i].speed * playerSpeed;
                if (enemyCars[i].y < -1.2f) {
                    enemyCars[i].active = 0;
                    score += (int)(1 * scoreMultiplier);
                    if (score > highScore) highScore = score;
                }

                if (!hasShield && checkCollision(playerX, playerY + jumpY, 0.06f, 0.08f,
                                                enemyCars[i].x, enemyCars[i].y, enemyCars[i].width, enemyCars[i].height)) {
                    currentState = GAME_OVER;
                    stopMusic();
                    playGameSound("Crash.wav");
                }
            }
        }

        /* Update jump */
       if (isJumping) {
    jumpY += jumpVelocity;        // move up
    jumpVelocity -= 0.006f;       // slower gravity for higher jump

    if (jumpY <= 0.0f) {          // landing
        jumpY = 0.0f;
        isJumping = 0;
        jumpVelocity = 0.0f;
        spawnParticles(playerX, playerY, DUST, 10);
        playGameSound("Land.wav");
    } else {
        spawnParticles(playerX, playerY, DUST, 1);
    }
}


        /* Update shield */
        if (hasShield) {
            shieldTimer -= 0.016f;
            if (shieldTimer <= 0.0f) {
                hasShield = 0;
            }
        }

        /* Update multiplier */
        if (scoreMultiplier > 1.0f) {
            multiplierTimer -= 0.016f;
            if (multiplierTimer <= 0.0f) {
                scoreMultiplier = 1.0f;
            }
        }

        /* Update particles */
        updateParticles();

        /* Update power-ups */
        updatePowerUps();

        /* Spawn enemies randomly */
        if (rand() % 100 < 3) spawnEnemyCar();

        /* Spawn power-ups */
        if (rand() % 1000 < 2) spawnPowerUp();
    }

    glutPostRedisplay();
    glutTimerFunc(16, update, 0);
}

/* Keyboard input */
void keyboard(unsigned char key, int x, int y) {
    if (currentState == MENU) {
        if (key == 13) { /* Enter */
            currentState = PLAYING;
            initGame();
        }
    } else if (currentState == PLAYING) {
        if (key == 'a' || key == 'A') { /* left (A key still works) */
            if (currentLane > 0) currentLane--;
            playerX = lanes[currentLane];
        } else if (key == 'd' || key == 'D') { /* right (D key still works) */
            if (currentLane < 4) currentLane++;
            playerX = lanes[currentLane];
        } else if (key == 'w' || key == 'W') { /* jump */
            if (!isJumping) {
                isJumping = 1;
                jumpVelocity = 0.08f;
                playGameSound("Jump.wav");
            }
        } else if (key == 's' || key == 'S') { /* brake */
            isBraking = 1;
        } else if (key == 27) { /* ESC */
            currentState = PAUSED;
        }
    } else if (currentState == PAUSED) {
        if (key == 27) currentState = PLAYING; /* resume */
    } else if (currentState == GAME_OVER) {
        if (key == 13) { /* Enter */
            currentState = MENU;
        }
    }
}

/* Keyboard up */
void keyboardUp(unsigned char key, int x, int y) {
    if (key == 's' || key == 'S') {
        isBraking = 0;
    }
}

/* Special keys */
void specialKeys(int key, int x, int y) {}

/* Draw menu */
void drawMenu() {
    drawTextLarge("3D CAR GAME", -0.3f, 0.4f);
    drawText("Press Enter to Start", -0.25f, 0.2f);
}

/* Draw pause menu */
void drawPauseMenu() {
    drawTextLarge("PAUSED", -0.15f, 0.0f);
    drawText("Press ESC to Resume", -0.25f, -0.2f);
}

/* Draw game over */
void drawGameOver() {
    drawTextLarge("GAME OVER", -0.25f, 0.1f);
    char buffer[50];
    sprintf(buffer, "Score: %d  High Score: %d", score, highScore);
    drawText(buffer, -0.25f, -0.1f);
    drawText("Press Enter to go to Menu", -0.3f, -0.3f);
}

/* Initialization */
void init() {
    glClearColor(0.2f, 0.6f, 0.9f, 1.0f);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-1,1,-1,1,-1,1);
    glMatrixMode(GL_MODELVIEW);
}

/* Main function */
int main(int argc, char** argv) {
    srand(time(NULL));
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(windowWidth, windowHeight);
    glutCreateWindow("3D Car Game");

    init();
    glutDisplayFunc(display);
    glutKeyboardFunc(keyboard);
    glutKeyboardUpFunc(keyboardUp);
    glutSpecialFunc(specialKeys);
    glutTimerFunc(16, update, 0);

    glutMainLoop();
    return 0;
}
