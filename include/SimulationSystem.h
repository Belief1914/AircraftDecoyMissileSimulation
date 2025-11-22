#pragma once
#ifndef SIMULATION_SYSTEM_H
#define SIMULATION_SYSTEM_H

#include "Vector3.h"
#include "SimulationParameters.h"
#include <vector>
#include <functional>
#include <string>

// 物体状态
struct State {
    Vector3 position;
    Vector3 velocity;
    Vector3 acceleration;
};

class SimulationSystem {
private:
    SimulationParameters params;
    State aircraft, missile, decoy;
    double currentTime;
    bool decoyReleased;
    bool simulationEnded;
    bool aircraftSurvived;
    std::vector<Vector3> aircraftTrajectory;
    std::vector<Vector3> missileTrajectory;
    std::vector<Vector3> decoyTrajectory;
    bool isTrackingMidpoint;
    bool missileDetonated;

public:
    SimulationSystem();
    void initialize(const SimulationParameters& newParams);
    void reset();
    void step();

    // 获取状态的方法
    const State& getAircraftState() const { return aircraft; }
    const State& getMissileState() const { return missile; }
    const State& getDecoyState() const { return decoy; }
    bool isDecoyReleased() const { return decoyReleased; }
    bool isSimulationEnded() const { return simulationEnded; }
    bool didAircraftSurvive() const { return aircraftSurvived; }
    double getCurrentTime() const { return currentTime; }
    bool isTrackingMidpointNow() const { return isTrackingMidpoint; }
    bool isMissileDetonated() const { return missileDetonated; }

    const std::vector<Vector3>& getAircraftTrajectory() const { return aircraftTrajectory; }
    const std::vector<Vector3>& getMissileTrajectory() const { return missileTrajectory; }
    const std::vector<Vector3>& getDecoyTrajectory() const { return decoyTrajectory; }
    const SimulationParameters& getParameters() const { return params; }

    Vector3 getMidpointPosition() const;

private:
    // 核心算法方法
    Vector3 calculateAircraftAccelerationPhase1(double t);
    Vector3 calculateAircraftAccelerationPhase2(double t);
    void updateAircraftPhase1(double t, double dt);
    void updateAircraftPhase2(double t, double dt);
    void updateMissilePhase1(double t, double dt);
    void updateMissilePhase2(double t, double dt);
    Vector3 calculateMissileAcceleration(double t, const Vector3& targetPos, const Vector3& targetVel);
    void releaseDecoy();
    void updateDecoy(double t, double dt);
    State rk4Integrate(const State& current, double t, double dt,
        std::function<Vector3(double, const State&)> accelFunc);
    bool checkDetonation();
};

#endif // SIMULATION_SYSTEM_H
