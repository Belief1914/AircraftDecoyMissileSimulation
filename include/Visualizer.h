#pragma once
#ifndef VISUALIZER_H
#define VISUALIZER_H

#include "SimulationSystem.h"
#include "SimulationParameters.h"
#include "GL/freeglut.h"
#include <GL/glu.h>
#include "imgui.h"
#include "imgui_impl_glut.h"
#include "imgui_impl_opengl2.h"
#include <vector>
#include <functional>
#include <sstream>
#include <iomanip>
#include <map>
#include <string>
#include <algorithm>

class Visualizer {
private:
    SimulationSystem simulator;
    SimulationParameters params;
    SimulationParameters pendingParams;

    // 显示设置
    float backgroundColor[3] = { 1.0f, 1.0f, 1.0f };
    int backgroundPreset = 0;
    float viewRotationX, viewRotationY;
    float viewDistance;
    bool showGrid;
    bool showTrajectories;
    bool autoRotate;
    bool showMidpoint;
    bool isRunning;
    bool singleStep;

    // 输入状态
    int mouseX, mouseY;
    bool mouseLeftDown;
    bool mouseRightDown;
    int windowWidth, windowHeight;

    // UI状态
    bool pendingChanges;
    std::map<std::string, char[64]> inputBuffers;
    bool uiInitialized;

public:
    Visualizer();
    void initialize(int argc, char** argv);
    void render();
    void update();
    void handleInput(unsigned char key, int x, int y);
    void handleSpecialInput(int key, int x, int y);
    void handleMouse(int button, int state, int x, int y);
    void handleMouseMotion(int x, int y);
    void handleReshape(int width, int height);

private:
    void initInputBuffers();
    void setupImGuiStyle();
    void resetSimulation();
    void applyParameters();
    void handleParameterUpdates();
    bool stableInputDouble(const char* label, double* value, double min_val, double max_val,
        double step, double step_fast, const char* format, const char* buffer_key);
    bool improvedInputDouble(const char* label, double* value, double step, double step_fast,
        const char* format, const char* buffer_key,
        double min_val = -1e10, double max_val = 1e10);

    // 渲染方法
    void renderScene();
    void renderGrid();
    void renderCoordinateSystem();
    void renderObject(const Vector3& pos, const Vector3& color, float size, bool isAircraft);
    void renderTrajectory(const std::vector<Vector3>& trajectory, const Vector3& color);
    void renderExplosion(const Vector3& pos, float size);

    // UI渲染方法
    void renderUI();
    void renderInitialConditions();
    void renderMissileParameters();
    void renderDecoyParameters();
    void renderEnvironmentParameters();
    void renderSimulationSettings();
    void renderDisplaySettings();
    void renderAboutWindow();

    void applyBackgroundPreset(int preset);
};

#endif // VISUALIZER_H
