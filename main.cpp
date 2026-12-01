#define NOMINMAX
#include <GL/freeglut.h>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <cstdlib>
#include <algorithm>

#include "CameraLighting.h"
#include "HeartGeometry.h"
#include "BloodFlow.h"

int   viewMode     = VIEW_DUAL;
float splitDist    = 1.6f;
float clipZ        = 0.18f;
float cardiacPhase = 0.0f;
float heartRate    = 72.0f;
bool  paused       = false;
int   windowWidth  = 1280;
int   windowHeight = 720;
float lastTime     = 0.0f;

static void drawText2D(float x, float y, const char* text, void* font,
                       float r = 0.92f, float g = 0.92f, float b = 0.92f) {
    if (!text || *text == '\0') return;

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0.0, static_cast<GLdouble>(windowWidth), 0.0, static_cast<GLdouble>(windowHeight));

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);

    glColor3f(r, g, b);
    glRasterPos2f(x, y);
    for (const char* c = text; *c != '\0'; ++c) {
        glutBitmapCharacter(font, *c);
    }

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);

    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

static void drawHUD() {
    float topY = static_cast<float>(windowHeight) - 24.0f;

    drawText2D(14.0f, topY, "3D HUMAN HEART - PUMPING SIMULATION", GLUT_BITMAP_HELVETICA_18, 1.0f, 1.0f, 1.0f);

    const char* subLabel = "EXTERNAL + CUTAWAY HEART MODEL";
    if (viewMode == VIEW_EXTERNAL) subLabel = "EXTERNAL HEART MODEL";
    else if (viewMode == VIEW_CUTAWAY) subLabel = "INTERNAL CUTAWAY HEART MODEL";
    else if (viewMode == VIEW_SPLIT) subLabel = "SPLIT HEART VIEW";

    drawText2D(14.0f, topY - 22.0f, subLabel, GLUT_BITMAP_HELVETICA_12, 0.85f, 0.85f, 0.85f);
    drawText2D(14.0f, topY - 38.0f, "Both heart models loaded successfully.", GLUT_BITMAP_HELVETICA_12, 0.72f, 0.78f, 0.85f);

    float rightX = static_cast<float>(windowWidth) - 265.0f;
    drawText2D(rightX, topY,          "E: External | C: Cutaway | B: Split", GLUT_BITMAP_HELVETICA_12, 0.92f, 0.92f, 0.92f);
    drawText2D(rightX, topY - 18.0f, "SPACE: Pause | +/-: Heart Rate",     GLUT_BITMAP_HELVETICA_12, 0.92f, 0.92f, 0.92f);
    drawText2D(rightX, topY - 36.0f, "Arrow Keys: Rotate | W/S: Zoom",      GLUT_BITMAP_HELVETICA_12, 0.92f, 0.92f, 0.92f);

    char hrBuf[64];
    snprintf(hrBuf, sizeof(hrBuf), "Heart Rate: %.0f BPM", heartRate);

    char stBuf[64];
    snprintf(stBuf, sizeof(stBuf), "STATUS: %s", paused ? "PAUSED" : "PUMPING");

    drawText2D(14.0f, 76.0f, "RED: Oxygenated Blood",   GLUT_BITMAP_HELVETICA_12, 1.00f, 0.28f, 0.24f);
    drawText2D(14.0f, 60.0f, "BLUE: Deoxygenated Blood", GLUT_BITMAP_HELVETICA_12, 0.28f, 0.62f, 1.00f);
    drawText2D(14.0f, 36.0f, hrBuf,                      GLUT_BITMAP_HELVETICA_12, 0.92f, 0.92f, 0.92f);
    drawText2D(14.0f, 20.0f, stBuf,                      GLUT_BITMAP_HELVETICA_12, 0.92f, 0.92f, 0.92f);
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    applyCamera();
    drawHeart(viewMode, cardiacPhase, splitDist, clipZ);
    drawBloodParticles(viewMode, splitDist);
    drawHUD();
    glutSwapBuffers();
}

void reshape(int w, int h) {
    if (h <= 0) h = 1;
    windowWidth  = w;
    windowHeight = h;

    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0, static_cast<GLdouble>(w) / static_cast<GLdouble>(h), 0.1, 100.0);
    glMatrixMode(GL_MODELVIEW);
}

void timer(int value) {
    (void)value;
    float currentTime = glutGet(GLUT_ELAPSED_TIME) * 0.001f;
    if (lastTime <= 0.0f) lastTime = currentTime;

    float dt = currentTime - lastTime;
    lastTime = currentTime;
    if (dt < 0.0f) dt = 0.0f;
    if (dt > 0.1f) dt = 0.016f;

    if (!paused) {
        cardiacPhase += dt * (heartRate / 60.0f);
        while (cardiacPhase >= 1.0f) cardiacPhase -= 1.0f;
        while (cardiacPhase <  0.0f) cardiacPhase += 1.0f;
        updateBloodFlow(dt, cardiacPhase);
    }

    glutPostRedisplay();
    glutTimerFunc(16, timer, 0);
}

void keyboard(unsigned char key, int x, int y) {
    (void)x; (void)y;
    switch (key) {
    case 'e':
    case 'E':
        viewMode = VIEW_EXTERNAL;
        break;
    case 'c':
    case 'C':
        viewMode = VIEW_CUTAWAY;
        break;
    case 'b':
    case 'B':
        viewMode = VIEW_SPLIT;
        break;
    case 'd':
    case 'D':
    case 'r':
    case 'R':
        viewMode = VIEW_DUAL;
        resetCamera();
        break;
    case ' ':
        paused = !paused;
        break;
    case '+':
    case '=':
        heartRate = std::min(180.0f, heartRate + 5.0f);
        break;
    case '-':
    case '_':
        heartRate = std::max(30.0f, heartRate - 5.0f);
        break;
    case 'w':
    case 'W':
        cameraZoom(0.5f);
        break;
    case 's':
    case 'S':
        cameraZoom(-0.5f);
        break;
    case 27:
        exit(0);
        break;
    default:
        break;
    }
    glutPostRedisplay();
}

void specialKeys(int key, int x, int y) {
    (void)x; (void)y;
    switch (key) {
    case GLUT_KEY_LEFT:  cameraRotate(-4.0f, 0.0f); break;
    case GLUT_KEY_RIGHT: cameraRotate( 4.0f, 0.0f); break;
    case GLUT_KEY_UP:    cameraRotate(0.0f, -4.0f); break;
    case GLUT_KEY_DOWN:  cameraRotate(0.0f,  4.0f); break;
    default: break;
    }
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH | GLUT_STENCIL | GLUT_MULTISAMPLE);
    glutInitWindowSize(windowWidth, windowHeight);
    glutCreateWindow("3D Human Heart - Pumping Simulation");

    initLighting();
    initHeartGeometry();
    initBloodFlow();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(specialKeys);
    glutMouseFunc(cameraMouseButton);
    glutMotionFunc(cameraMouseMotion);
    glutMouseWheelFunc(cameraMouseWheel);

    glutTimerFunc(16, timer, 0);
    reshape(windowWidth, windowHeight);
    glutMainLoop();
    return 0;
}
