#ifndef HEART_GEOMETRY_H
#define HEART_GEOMETRY_H

#include <GL/freeglut.h>

enum ViewMode {
    VIEW_DUAL     = 0, // Side-by-side External + Cutaway (matches video default)
    VIEW_EXTERNAL = 1, // [E] External intact heart view
    VIEW_CUTAWAY  = 2, // [C] Internal cutaway view
    VIEW_SPLIT    = 3  // [B] Split / separated view
};

void initHeartGeometry();
float computePulseScale(float cardiacPhase, bool isAtrium);
void drawHeartModel(bool cutaway, float splitOffsetX, float cardiacPhase);
void drawHeart(int viewMode, float cardiacPhase, float splitDist, float clipZ);

#endif // HEART_GEOMETRY_H
