#include "HeartGeometry.h"
#include <cmath>
#include <algorithm>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static GLUquadric* s_quadric = nullptr;

static void drawEllipsoid(float rx, float ry, float rz, int stacks, int slices) {
    for (int i = 0; i < stacks; ++i) {
        float lat0 = static_cast<float>(M_PI) * (-0.5f + static_cast<float>(i) / stacks);
        float z0   = std::sin(lat0);
        float zr0  = std::cos(lat0);

        float lat1 = static_cast<float>(M_PI) * (-0.5f + static_cast<float>(i + 1) / stacks);
        float z1   = std::sin(lat1);
        float zr1  = std::cos(lat1);

        glBegin(GL_QUAD_STRIP);
        for (int j = 0; j <= slices; ++j) {
            float lng = 2.0f * static_cast<float>(M_PI) * static_cast<float>(j) / slices;
            float x   = std::cos(lng);
            float y   = std::sin(lng);

            glNormal3f(x * zr0 / rx, y * zr0 / ry, z0 / rz);
            glVertex3f(rx * x * zr0, ry * y * zr0, rz * z0);

            glNormal3f(x * zr1 / rx, y * zr1 / ry, z1 / rz);
            glVertex3f(rx * x * zr1, ry * y * zr1, rz * z1);
        }
        glEnd();
    }
}

static void drawVesselSegment(float x1, float y1, float z1,
                              float x2, float y2, float z2,
                              float r1, float r2, int slices = 20) {
    float dx = x2 - x1;
    float dy = y2 - y1;
    float dz = z2 - z1;
    float len = std::sqrt(dx * dx + dy * dy + dz * dz);
    if (len < 1e-5f) return;

    glPushMatrix();
    glTranslatef(x1, y1, z1);

    float ux = dx / len, uy = dy / len, uz = dz / len;
    float angle = std::acos(std::max(-1.0f, std::min(1.0f, uz))) * 180.0f / static_cast<float>(M_PI);
    float ax = -uy;
    float ay = ux;
    float az = 0.0f;
    if (std::abs(ax) + std::abs(ay) > 1e-5f) {
        glRotatef(angle, ax, ay, az);
    } else if (uz < 0.0f) {
        glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
    }

    gluCylinder(s_quadric, r1, r2, len, slices, 1);
    glPopMatrix();
}

static void drawCurvedTube(const float pts[][3], int count, float radius, int slices = 20) {
    for (int i = 0; i < count - 1; ++i) {
        drawVesselSegment(pts[i][0], pts[i][1], pts[i][2],
                          pts[i + 1][0], pts[i + 1][1], pts[i + 1][2],
                          radius, radius, slices);
        glPushMatrix();
        glTranslatef(pts[i + 1][0], pts[i + 1][1], pts[i + 1][2]);
        glutSolidSphere(radius * 0.99f, slices, 12);
        glPopMatrix();
    }
}

void initHeartGeometry() {
    if (!s_quadric) {
        s_quadric = gluNewQuadric();
        gluQuadricNormals(s_quadric, GLU_SMOOTH);
    }
}

float computePulseScale(float cardiacPhase, bool isAtrium) {
    float pulse = 0.0f;
    if (isAtrium) {
        if (cardiacPhase < 0.18f) {
            float u = cardiacPhase / 0.18f;
            pulse = -0.06f * std::sin(u * static_cast<float>(M_PI));
        } else {
            float u = (cardiacPhase - 0.18f) / 0.82f;
            pulse = 0.03f * std::sin(u * static_cast<float>(M_PI));
        }
    } else {
        if (cardiacPhase >= 0.15f && cardiacPhase < 0.48f) {
            float u = (cardiacPhase - 0.15f) / 0.33f;
            pulse = -0.09f * std::sin(u * static_cast<float>(M_PI));
        } else {
            float u = (cardiacPhase >= 0.48f) ? (cardiacPhase - 0.48f) / 0.52f : (cardiacPhase + 0.52f) / 0.52f;
            pulse = 0.04f * std::sin(u * static_cast<float>(M_PI));
        }
    }
    return 1.0f + pulse;
}

static void drawVessels(float pulseVent) {
    glColor3f(0.18f, 0.36f, 0.72f);
    const float svc[][3] = {
        {  0.90f,  2.75f, -0.15f },
        {  0.88f,  1.85f, -0.12f },
        {  0.82f,  1.15f, -0.05f }
    };
    drawCurvedTube(svc, 3, 0.24f * pulseVent);

    const float ivc[][3] = {
        {  0.85f, -1.35f, -0.25f },
        {  0.84f, -0.20f, -0.15f },
        {  0.82f,  0.65f, -0.05f }
    };
    drawCurvedTube(ivc, 3, 0.25f * pulseVent);

    glColor3f(0.20f, 0.42f, 0.80f);
    const float ptMain[][3] = {
        {  0.48f,  0.35f,  0.52f },
        {  0.35f,  1.45f,  0.62f },
        {  0.05f,  2.05f,  0.45f }
    };
    drawCurvedTube(ptMain, 3, 0.27f * pulseVent);

    const float paLeft[][3] = {
        {  0.05f,  2.05f,  0.45f },
        { -0.65f,  2.15f,  0.25f },
        { -1.35f,  2.00f,  0.05f }
    };
    drawCurvedTube(paLeft, 3, 0.19f * pulseVent);

    const float paRight[][3] = {
        {  0.05f,  2.05f,  0.45f },
        {  0.75f,  2.20f,  0.15f },
        {  1.35f,  2.05f, -0.05f }
    };
    drawCurvedTube(paRight, 3, 0.18f * pulseVent);

    glColor3f(0.76f, 0.16f, 0.15f);
    const float pvLeftUpper[][3] = {
        { -1.55f,  1.25f, -0.35f },
        { -1.15f,  1.15f, -0.20f },
        { -0.82f,  1.05f, -0.08f }
    };
    drawCurvedTube(pvLeftUpper, 3, 0.13f);

    const float pvLeftLower[][3] = {
        { -1.50f,  0.75f, -0.35f },
        { -1.12f,  0.80f, -0.20f },
        { -0.82f,  0.88f, -0.08f }
    };
    drawCurvedTube(pvLeftLower, 3, 0.13f);

    glColor3f(0.84f, 0.15f, 0.13f);
    const float aorta[][3] = {
        { -0.25f,  0.55f,  0.18f },
        { -0.22f,  1.85f,  0.22f },
        { -0.05f,  2.55f,  0.05f },
        {  0.45f,  2.65f, -0.28f },
        {  0.62f,  1.65f, -0.52f },
        {  0.58f, -1.20f, -0.55f }
    };
    drawCurvedTube(aorta, 6, 0.30f * pulseVent);

    const float br1[][3] = { {  0.12f, 2.55f, -0.05f }, {  0.22f, 3.25f, -0.05f } };
    const float br2[][3] = { { -0.05f, 2.55f,  0.02f }, { -0.05f, 3.25f,  0.02f } };
    const float br3[][3] = { { -0.22f, 2.48f,  0.08f }, { -0.34f, 3.15f,  0.08f } };
    drawCurvedTube(br1, 2, 0.10f);
    drawCurvedTube(br2, 2, 0.09f);
    drawCurvedTube(br3, 2, 0.09f);
}

static void drawCoronaryArt(float pulseVent) {
    glColor3f(0.72f, 0.12f, 0.12f);
    const float lad[][3] = {
        { -0.15f,  1.35f,  0.72f },
        { -0.05f,  0.55f,  0.98f },
        { -0.18f, -0.45f,  0.88f },
        { -0.35f, -1.35f,  0.58f }
    };
    drawCurvedTube(lad, 4, 0.045f * pulseVent, 10);

    glColor3f(0.18f, 0.34f, 0.68f);
    const float gcv[][3] = {
        { -0.24f, -1.25f,  0.62f },
        { -0.12f, -0.25f,  0.95f },
        {  0.10f,  0.65f,  0.92f },
        {  0.65f,  0.85f,  0.55f }
    };
    drawCurvedTube(gcv, 4, 0.038f * pulseVent, 10);
}

static void drawChamberInteriorAndValves(float pulseVent, float cardiacPhase) {
    // Openness factor for valves during cardiac cycle
    float avOpen = (cardiacPhase < 0.15f || cardiacPhase >= 0.45f) ? 1.0f : 0.15f;

    // Dark inner cavity backing
    glColor3f(0.22f, 0.05f, 0.06f);
    glPushMatrix();
    glTranslatef(0.55f, -0.35f, 0.10f);
    drawEllipsoid(0.55f * pulseVent, 0.95f * pulseVent, 0.52f * pulseVent, 18, 22);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(-0.52f, -0.35f, 0.05f);
    drawEllipsoid(0.58f * pulseVent, 1.00f * pulseVent, 0.56f * pulseVent, 18, 22);
    glPopMatrix();

    // Interventricular septum wall
    glColor3f(0.66f, 0.22f, 0.21f);
    glPushMatrix();
    glTranslatef(0.02f, -0.35f, 0.12f);
    drawEllipsoid(0.18f * pulseVent, 0.98f * pulseVent, 0.62f * pulseVent, 16, 18);
    glPopMatrix();

    // Tricuspid & Mitral pale fibrous valve leaflets
    glColor3f(0.88f, 0.78f, 0.70f);
    glPushMatrix();
    glTranslatef(0.56f, 0.38f, 0.25f);
    glRotatef(18.0f + avOpen * 22.0f, 0.0f, 0.0f, 1.0f);
    drawEllipsoid(0.42f * (1.0f - 0.25f * avOpen), 0.07f, 0.35f, 10, 14);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(-0.54f, 0.38f, 0.22f);
    glRotatef(-18.0f - avOpen * 22.0f, 0.0f, 0.0f, 1.0f);
    drawEllipsoid(0.44f * (1.0f - 0.25f * avOpen), 0.07f, 0.36f, 10, 14);
    glPopMatrix();
}

void drawHeartModel(bool cutaway, float splitOffsetX, float cardiacPhase) {
    float pulseAtr  = computePulseScale(cardiacPhase, true);
    float pulseVent = computePulseScale(cardiacPhase, false);

    glPushMatrix();
    glTranslatef(splitOffsetX, 0.0f, 0.0f);

    if (cutaway) {
        drawChamberInteriorAndValves(pulseVent, cardiacPhase);

        GLdouble clipPlane[4] = { 0.0, 0.0, -1.0, 0.18 };
        glEnable(GL_CLIP_PLANE0);
        glClipPlane(GL_CLIP_PLANE0, clipPlane);
    }

    // Right Atrium
    glPushMatrix();
    glTranslatef(0.72f, 0.95f, 0.08f);
    glColor3f(0.68f, 0.24f, 0.23f);
    drawEllipsoid(0.68f * pulseAtr, 0.68f * pulseAtr, 0.64f * pulseAtr, 20, 24);
    glPopMatrix();

    // Left Atrium
    glPushMatrix();
    glTranslatef(-0.68f, 0.95f, -0.05f);
    glColor3f(0.72f, 0.22f, 0.21f);
    drawEllipsoid(0.64f * pulseAtr, 0.64f * pulseAtr, 0.60f * pulseAtr, 20, 24);
    glPopMatrix();

    // Right Ventricle
    glPushMatrix();
    glTranslatef(0.52f, -0.35f, 0.18f);
    glRotatef(-14.0f, 0.0f, 0.0f, 1.0f);
    glColor3f(0.74f, 0.25f, 0.23f);
    drawEllipsoid(0.76f * pulseVent, 1.15f * pulseVent, 0.72f * pulseVent, 24, 28);
    glPopMatrix();

    // Left Ventricle
    glPushMatrix();
    glTranslatef(-0.48f, -0.42f, 0.12f);
    glRotatef(18.0f, 0.0f, 0.0f, 1.0f);
    glColor3f(0.78f, 0.23f, 0.21f);
    drawEllipsoid(0.82f * pulseVent, 1.28f * pulseVent, 0.78f * pulseVent, 24, 28);
    glPopMatrix();

    // Cardiac Apex
    glPushMatrix();
    glTranslatef(-0.18f, -1.62f, 0.14f);
    glRotatef(26.0f, 0.0f, 0.0f, 1.0f);
    glColor3f(0.75f, 0.22f, 0.20f);
    drawEllipsoid(0.46f * pulseVent, 0.55f * pulseVent, 0.44f * pulseVent, 16, 20);
    glPopMatrix();

    drawVessels(pulseVent);
    if (!cutaway) {
        drawCoronaryArt(pulseVent);
    }

    if (cutaway) {
        glDisable(GL_CLIP_PLANE0);
    }

    glPopMatrix();
}

void drawHeart(int viewMode, float cardiacPhase, float splitDist, float clipZ) {
    (void)clipZ;

    if (viewMode == VIEW_DUAL) {
        drawHeartModel(false, -2.55f, cardiacPhase);
        drawHeartModel(true,   2.55f, cardiacPhase);
    } else if (viewMode == VIEW_EXTERNAL) {
        drawHeartModel(false, 0.0f, cardiacPhase);
    } else if (viewMode == VIEW_CUTAWAY) {
        drawHeartModel(true,  0.0f, cardiacPhase);
    } else if (viewMode == VIEW_SPLIT) {
        float offset = std::max(0.8f, splitDist);
        drawHeartModel(false, -offset, cardiacPhase);
        drawHeartModel(true,   offset, cardiacPhase);
    }
}
