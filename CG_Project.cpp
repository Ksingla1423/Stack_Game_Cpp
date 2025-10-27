#include <GL/glut.h>
#include <vector>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <string>

struct Block {
    float x, y, z;
    float width, depth, height;
    float r, g, b;
    bool falling = false;
    float fallSpeed = 0.0f;
    bool perfectPulse = false;
    float pulseScale = 1.0f;
    int pulseTimer = 0;
};

std::vector<Block> blocks;
Block movingBlock;
float moveSpeed = 0.022f;
bool movingPositive = true;
bool moveAlongX = true;
bool gameOver = false;
int score = 0;
float cameraY = 5.0f;
float cameraTilt = 0.0f;
float cameraShake = 0.0f;
bool restartReady = false;

// New variables for showing "Perfect!"
bool showPerfectText = false;
int perfectTextTimer = 0;

// HSV to RGB conversion
void HSVtoRGB(float h, float s, float v, float& r, float& g, float& b) {
    int i = int(h * 6);
    float f = h * 6 - i;
    float p = v * (1 - s);
    float q = v * (1 - f * s);
    float t = v * (1 - (1 - f) * s);
    switch (i % 6) {
    case 0: r = v, g = t, b = p; break;
    case 1: r = q, g = v, b = p; break;
    case 2: r = p, g = v, b = t; break;
    case 3: r = p, g = q, b = v; break;
    case 4: r = t, g = p, b = v; break;
    case 5: r = v, g = p, b = q; break;
    }
}

void initBlock() {
    float lastY = blocks.back().y + blocks.back().height;
    float r, g, b;
    HSVtoRGB((score % 360) / 360.0f, 0.5f, 0.85f, r, g, b);
    movingBlock = {
        moveAlongX ? -1.5f : 0.0f,
        lastY,
        moveAlongX ? 0.0f : -1.5f,
        blocks.back().width,
        blocks.back().depth,
        0.2f,
        r, g, b
    };
}

void drawBlock(const Block& b) {
    glPushMatrix();
    glTranslatef(b.x, b.y, b.z);
    float scale = b.pulseScale;
    glScalef(b.width * scale, b.height * scale, b.depth * scale);
    glColor3f(b.r, b.g, b.b);
    glutSolidCube(1.0);
    glPopMatrix();
}

void drawGradientBackground() {
    glDisable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, 1, 0, 1, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glBegin(GL_QUADS);
    glColor3f(0.3f, 0.5f, 0.9f);
    glVertex2f(0.0f, 1.0f);
    glVertex2f(1.0f, 1.0f);
    glColor3f(0.8f, 0.9f, 1.0f);
    glVertex2f(1.0f, 0.0f);
    glVertex2f(0.0f, 0.0f);
    glEnd();
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glEnable(GL_DEPTH_TEST);
}

void drawText(float x, float y, const std::string& text, float scale = 1.0f) {
    glDisable(GL_LIGHTING);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, 800, 0, 600);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glScalef(scale, scale, 1.0f);
    glColor3f(1, 1, 1);
    glRasterPos2f(x / scale, y / scale);
    for (char c : text)
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, c);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glEnable(GL_LIGHTING);
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    drawGradientBackground();
    glLoadIdentity();

    float camShakeX = (rand() % 100 - 50) / 5000.0f * cameraShake;
    float camShakeY = (rand() % 100 - 50) / 5000.0f * cameraShake;

    gluLookAt(3 * cos(cameraTilt) + camShakeX, cameraY + camShakeY, 6,
        0, cameraY - 5, 0,
        0, 1, 0);

    for (const auto& b : blocks)
        drawBlock(b);

    if (!gameOver)
        drawBlock(movingBlock);

    drawText(340, 540, "Score: " + std::to_string(score), 1.8f);

    if (showPerfectText)
        drawText(360, 500, "Perfect!", 2.0f);

    if (gameOver)
        drawText(300, 300, "Game Over! Press R", 1.5f);

    glutSwapBuffers();
}

void trimBlock(Block& newBlock) {
    const Block& last = blocks.back();
    float delta = moveAlongX ? (newBlock.x - last.x) : (newBlock.z - last.z);

    if (std::abs(delta) >= (moveAlongX ? newBlock.width : newBlock.depth)) {
        gameOver = true;
        restartReady = true;
        cameraShake = 0.5f;
        return;
    }

    float overlap = (moveAlongX ? newBlock.width : newBlock.depth) - std::abs(delta);

    if (std::abs(delta) < 0.05f) {
        Block perfect = newBlock;
        perfect.perfectPulse = true;
        perfect.pulseTimer = 20;
        blocks.push_back(perfect);
        score++;
        moveAlongX = !moveAlongX;
        initBlock();

        // Show "Perfect!"
        showPerfectText = true;
        perfectTextTimer = 30; // show for 30 frames
        return;
    }

    Block fallingPiece = newBlock;
    fallingPiece.falling = true;
    fallingPiece.fallSpeed = 0.01f;

    if (moveAlongX) {
        fallingPiece.width = std::abs(delta);
        newBlock.x -= delta / 2.0f;
        newBlock.width = overlap;
        if (delta > 0)
            fallingPiece.x = newBlock.x + (overlap / 2.0f) + (fallingPiece.width / 2.0f);
        else
            fallingPiece.x = newBlock.x - (overlap / 2.0f) - (fallingPiece.width / 2.0f);
    }
    else {
        fallingPiece.depth = std::abs(delta);
        newBlock.z -= delta / 2.0f;
        newBlock.depth = overlap;
        if (delta > 0)
            fallingPiece.z = newBlock.z + (overlap / 2.0f) + (fallingPiece.depth / 2.0f);
        else
            fallingPiece.z = newBlock.z - (overlap / 2.0f) - (fallingPiece.depth / 2.0f);
    }

    blocks.push_back(fallingPiece);
    blocks.push_back(newBlock);
    score++;
    moveAlongX = !moveAlongX;
    initBlock();
}

void update(int value) {
    moveSpeed = 0.022f + score * 0.0004f;

    if (!gameOver) {
        if (moveAlongX) {
            movingBlock.x += movingPositive ? moveSpeed : -moveSpeed;
            if (movingBlock.x > 1.5f) movingPositive = false;
            if (movingBlock.x < -1.5f) movingPositive = true;
        }
        else {
            movingBlock.z += movingPositive ? moveSpeed : -moveSpeed;
            if (movingBlock.z > 1.5f) movingPositive = false;
            if (movingBlock.z < -1.5f) movingPositive = true;
        }

        cameraY += (blocks.back().y + 5 - cameraY) * 0.05f;
        cameraTilt += (moveAlongX ? movingBlock.x : movingBlock.z) * 0.002f;
    }
    else {
        // Keep cameraY fixed after game over to maintain stack position
        cameraTilt *= 0.95f;
        cameraShake *= 0.9f;
    }

    if (showPerfectText) {
        perfectTextTimer--;
        if (perfectTextTimer <= 0)
            showPerfectText = false;
    }

    for (auto& b : blocks) {
        if (b.falling) {
            b.y -= b.fallSpeed;
            b.fallSpeed += 0.002f;
        }
        if (b.perfectPulse && b.pulseTimer > 0) {
            b.pulseScale = 1.0f + 0.2f * sin(3.14f * b.pulseTimer / 20.0f);
            b.pulseTimer--;
        }
        else {
            b.perfectPulse = false;
            b.pulseScale = 1.0f;
        }
    }

    glutPostRedisplay();
    glutTimerFunc(16, update, 0);
}

void keyboard(unsigned char key, int x, int y) {
    if (key == ' ' && !gameOver)
        trimBlock(movingBlock);
    if (key == 'r' && gameOver && restartReady) {
        blocks.clear();
        Block base = { 0.0f, 0.0f, 0.0f, 2.0f, 2.0f, 0.2f, 0.4f, 0.8f, 0.4f };
        blocks.push_back(base);
        score = 0;
        gameOver = false;
        restartReady = false;
        moveAlongX = true;
        cameraY = 5.0f;
        cameraTilt = 0.0f;
        showPerfectText = false;
        perfectTextTimer = 0;
        initBlock();
    }
}

void reshape(int w, int h) {
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0, double(w) / double(h), 1.0, 100.0);
    glMatrixMode(GL_MODELVIEW);
}

void setupLighting() {
    GLfloat light_position[] = { 2.0, 6.0, 3.0, 1.0 };
    GLfloat light_diffuse[] = { 1.0, 1.0, 1.0, 1.0 };
    GLfloat light_ambient[] = { 0.3, 0.3, 0.3, 1.0 };
    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHTING);
    glLightfv(GL_LIGHT0, GL_POSITION, light_position);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, light_diffuse);
    glLightfv(GL_LIGHT0, GL_AMBIENT, light_ambient);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    glEnable(GL_NORMALIZE);
    glShadeModel(GL_SMOOTH);
}

void init() {
    glEnable(GL_DEPTH_TEST);
    setupLighting();
    srand(static_cast<unsigned>(time(0)));
    Block base = { 0.0f, 0.0f, 0.0f, 2.0f, 2.0f, 0.2f, 0.4f, 0.8f, 0.4f };
    blocks.push_back(base);
    initBlock();
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(800, 600);
    glutCreateWindow("Stack Game - Ultra Polished");
    init();
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutTimerFunc(16, update, 0);
    glutMainLoop();
    return 0;
}
