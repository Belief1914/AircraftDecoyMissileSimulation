#ifndef SIMULATION_PARAMETERS_H
#define SIMULATION_PARAMETERS_H

#include "Vector3.h"

struct SimulationParameters {
    // 初始条件
    Vector3 missileInitialPos = Vector3(0, 0, 0);
    Vector3 aircraftInitialPos = Vector3(0, 0, 10000);
    double aircraftInitialSpeed = 205.0;

    // 导弹参数
    double killRadius = 150.0;
    double triggerRadius = 120.0;
    double missileMaxSpeed = 800.0;
    double missileBoostTime = 5.0;

    // 诱饵参数
    double decoyReleaseTime = 15.0;
    double airDensity = 1.225;
    double decoyDragCoeff = 0.5;
    double decoyLifetime = 10.0;
    double decoyMass = 5.0;
    double decoyArea = 0.02;
    double speedRatio = 1.0;

    // 释放角度
    double azimuthAngle = 0.0; // θ
    double elevationAngle = 0.0; // φ

    // 仿真步长
    double simulationStep = 0.1;
};

#endif // SIMULATION_PARAMETERS_H