/**
 * 软件名称：Aircraft-Decoy-Missile Simulation System（飞机—诱饵—导弹三方对抗仿真软件）
 * 版本号：V1.0.0
 * 著作权人：白强、陈赛楠、张恒
 * 开发完成日期：2025
 * 版权声明：©2025 著作权人所有，未经授权不得复制、传播或修改
 * 文件功能：仿真核心逻辑实现，包含飞机、导弹、诱饵的运动状态计算、轨迹追踪、引爆判断等核心算法
 */

#include "SimulationSystem.h"
#include <cmath>
#include <algorithm>
#include <iostream>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

 /**
  * 构造函数：初始化仿真系统状态
  * 逻辑说明：调用reset方法，将所有仿真参数、物体状态重置为默认值
  */

SimulationSystem::SimulationSystem() {
    reset();
}

/**
 * 函数功能：初始化仿真参数
 * 参数说明：newParams-自定义仿真参数（如初始位置、速度、引爆半径等）
 * 逻辑说明：替换默认仿真参数，并重设仿真状态，支持用户自定义参数启动仿真
 */
void SimulationSystem::initialize(const SimulationParameters& newParams) {
    params = newParams;
    reset();
}

/**
 * 函数功能：重置仿真系统到初始状态
 * 逻辑步骤：
 * 1. 初始化飞机、导弹、诱饵的位置、速度、加速度（基于当前仿真参数）；
 * 2. 重置时间、状态标识（诱饵未释放、仿真未结束、飞机未存活等）；
 * 3. 清空轨迹记录容器，添加初始位置到轨迹（用于后续绘制轨迹线）。
 */
void SimulationSystem::reset() {
    aircraft.position = params.aircraftInitialPos;
    aircraft.velocity = Vector3(params.aircraftInitialSpeed, 0, 0);
    aircraft.acceleration = Vector3(0, 0, 0);

    missile.position = params.missileInitialPos;
    missile.velocity = Vector3(0, 0, 0);
    missile.acceleration = Vector3(0, 0, 0);

    decoy.position = Vector3(0, 0, 0);
    decoy.velocity = Vector3(0, 0, 0);
    decoy.acceleration = Vector3(0, 0, 0);

    currentTime = 0;
    decoyReleased = false;
    simulationEnded = false;
    aircraftSurvived = false;
    isTrackingMidpoint = false;
    missileDetonated = false;

    aircraftTrajectory.clear();
    missileTrajectory.clear();
    decoyTrajectory.clear();

    aircraftTrajectory.push_back(aircraft.position);
    missileTrajectory.push_back(missile.position);
}

/**
 * 函数功能：执行单个仿真时间步的更新
 * 逻辑步骤：
 * 1. 根据当前时间判断处于第一阶段（导弹追踪飞机）还是第二阶段（诱饵释放后）；
 * 2. 分别调用对应阶段的飞机和导弹状态更新函数，计算位置、速度、加速度；
 * 3. 若处于第二阶段且诱饵未释放，调用释放诱饵函数初始化诱饵状态；
 * 4. 更新诱饵状态（若已释放且在寿命期内）；
 * 5. 记录当前飞机、导弹、诱饵位置到轨迹容器，用于后续绘制轨迹线；
 * 6. 检查引爆条件，若满足则标记导弹已引爆并结束仿真；
 * 7. 若仿真时间超过诱饵释放后40秒，结束仿真并标记飞机存活。
 */
void SimulationSystem::step() {
    if (simulationEnded) return;

    double dt = params.simulationStep;
    currentTime += dt;

    if (currentTime < params.decoyReleaseTime) {
        // 第一阶段：导弹追踪飞机
        isTrackingMidpoint = false;
        updateAircraftPhase1(currentTime, dt);
        updateMissilePhase1(currentTime, dt);
    }
    else {
        // 第二阶段：释放诱饵后
        if (!decoyReleased) {
            releaseDecoy();
        }
        updateAircraftPhase2(currentTime, dt);
        updateMissilePhase2(currentTime, dt);

        if (decoyReleased && currentTime < params.decoyReleaseTime + params.decoyLifetime) {
            updateDecoy(currentTime, dt);
        }
    }

    aircraftTrajectory.push_back(aircraft.position);
    missileTrajectory.push_back(missile.position);
    if (decoyReleased) {
        decoyTrajectory.push_back(decoy.position);
    }

    // 在每个时间步都检查引爆条件
    if (!missileDetonated && checkDetonation()) {
        missileDetonated = true;
        simulationEnded = true;
    }

    if (currentTime > params.decoyReleaseTime + 40.0) {
        simulationEnded = true;
        aircraftSurvived = true;
    }
}


// 获取中点E的位置
Vector3 SimulationSystem::getMidpointPosition() const {
    if (decoyReleased && currentTime < params.decoyReleaseTime + params.decoyLifetime) {
        return Vector3(
            (aircraft.position.x + decoy.position.x) / 2,
            (aircraft.position.y + decoy.position.y) / 2,
            (aircraft.position.z + decoy.position.z) / 2
        );
    }
    return aircraft.position;
}

// 飞机加速度计算 - 第一阶段
Vector3 SimulationSystem::calculateAircraftAccelerationPhase1(double t) {
    double ax = 0.12 * exp(-0.8 * t) + 0.08 * sin(1.2 * t);
    double ay = 0.25 * sin(2.5 * t + M_PI / 4);
    double az = 0.22 * sin(2.0 * t) + 0.05;
    return Vector3(ax, ay, az);
}

// 飞机加速度计算 - 第二阶段
Vector3 SimulationSystem::calculateAircraftAccelerationPhase2(double t) {
    double t_rel = t - params.decoyReleaseTime;
    double ax, ay, az;

    if (t_rel <= 4.5) {
        ax = 4.9 * (1 - exp(-t_rel / 1.5));
        ay = 88.2 * sin(M_PI * t_rel / 9);
        az = -29.4 * sin(M_PI * t_rel / 4.5);
    }
    else if (t_rel <= 6.5) {
        ax = 88.2;
        ay = -29.4;
        az = 4.9;
    }
    else if (t_rel <= 12.0) {
        ax = 4.9 * exp(-(t_rel - 6.5) / 2);
        ay = 88.2 * cos(M_PI * (t_rel - 6.5) / 11);
        az = -29.4 * cos(M_PI * (t_rel - 6.5) / 5.5);
    }
    else {
        ax = 0.98;
        ay = 0;
        az = 0;
    }
    return Vector3(ax, ay, az);
}

// 飞机状态更新 - 第一阶段
void SimulationSystem::updateAircraftPhase1(double t, double dt) {
    auto accelFunc = [this](double time, const State& state) {
        return calculateAircraftAccelerationPhase1(time);
        };
    aircraft = rk4Integrate(aircraft, t, dt, accelFunc);
}

// 飞机状态更新 - 第二阶段
void SimulationSystem::updateAircraftPhase2(double t, double dt) {
    auto accelFunc = [this](double time, const State& state) {
        return calculateAircraftAccelerationPhase2(time);
        };
    aircraft = rk4Integrate(aircraft, t, dt, accelFunc);
}

// 导弹追踪逻辑 - 第一阶段
void SimulationSystem::updateMissilePhase1(double t, double dt) {
    Vector3 targetPos = aircraft.position;
    Vector3 targetVel = aircraft.velocity;

    auto accelFunc = [this, targetPos, targetVel](double time, const State& state) {
        return calculateMissileAcceleration(time, targetPos, targetVel);
        };

    missile = rk4Integrate(missile, t, dt, accelFunc);

    // 确保导弹在被动段保持最大速度
    if (t >= params.missileBoostTime) {
        double current_speed = missile.velocity.length();
        if (current_speed > 0) {
            missile.velocity = missile.velocity.normalize() * params.missileMaxSpeed;
        }
    }
}

// 导弹追踪逻辑 - 第二阶段
void SimulationSystem::updateMissilePhase2(double t, double dt) {
    Vector3 targetPos, targetVel;

    if (decoyReleased && currentTime < params.decoyReleaseTime + params.decoyLifetime) {
        // 追踪中点E
        isTrackingMidpoint = true;
        targetPos = Vector3(
            (aircraft.position.x + decoy.position.x) / 2,
            (aircraft.position.y + decoy.position.y) / 2,
            (aircraft.position.z + decoy.position.z) / 2
        );
        // 中点E的速度是飞机和诱饵速度的平均值
        targetVel = (aircraft.velocity + decoy.velocity) * 0.5;
    }
    else {
        // 追踪飞机A
        isTrackingMidpoint = false;
        targetPos = aircraft.position;
        targetVel = aircraft.velocity;
    }

    auto accelFunc = [this, targetPos, targetVel](double time, const State& state) {
        return calculateMissileAcceleration(time, targetPos, targetVel);
        };

    missile = rk4Integrate(missile, t, dt, accelFunc);

    // 确保导弹在被动段保持最大速度
    if (t >= params.missileBoostTime) {
        double current_speed = missile.velocity.length();
        if (current_speed > 0) {
            missile.velocity = missile.velocity.normalize() * params.missileMaxSpeed;
        }
    }
}

// 导弹加速度计算，
Vector3 SimulationSystem::calculateMissileAcceleration(double t, const Vector3& targetPos, const Vector3& targetVel) {
    Vector3 toTarget = targetPos - missile.position;
    double distance = toTarget.length();

    if (distance < 1e-6) return Vector3(0, 0, 0);

    if (t < params.missileBoostTime) {
        // 主动段：恒定加速度指向目标
        double a0 = params.missileMaxSpeed / params.missileBoostTime;
        return toTarget.normalize() * a0;
    }
    else {
        // 被动段：

        // 计算相对位置和相对速度
        Vector3 r_AC = targetPos - missile.position;
        Vector3 V_relative = targetVel - missile.velocity;

        // 计算视线角速度 ω_los = |r × V| / R^2
        Vector3 cross_product = r_AC.cross(V_relative);
        double cross_magnitude = cross_product.length();
        double R_sq = distance * distance;

        double omega_los = (R_sq > 1e-6) ? cross_magnitude / R_sq : 0.0;

        // 计算法向加速度 a_n = V_cmax * ω_los
        double a_n = params.missileMaxSpeed * omega_los;

        // 如果视线角速度太小，使用最小转向加速度
        if (omega_los < 0.01) {
            a_n = 20.0; // 最小转向加速度
        }

        // 限制最大法向加速度
        double max_normal_acceleration = 150.0;
        a_n = std::min(a_n, max_normal_acceleration);

        // 计算转向方向（垂直于当前速度方向）
        Vector3 current_velocity_dir = missile.velocity.normalize();
        Vector3 turn_direction;

        if (cross_magnitude > 1e-6) {
            // 使用叉积方向作为转向方向
            Vector3 rotation_axis = cross_product.normalize();
            turn_direction = rotation_axis.cross(current_velocity_dir);
            turn_direction = turn_direction.normalize();
        }
        else {
            // 如果视线角速度很小，直接朝向目标
            Vector3 to_target_dir = toTarget.normalize();
            double dot_product = current_velocity_dir.dot(to_target_dir);
            dot_product = std::max(-1.0, std::min(1.0, dot_product));

            if (fabs(dot_product) < 0.999) {
                turn_direction = (to_target_dir - current_velocity_dir * dot_product).normalize();
            }
            else {
                turn_direction = Vector3(0, 0, 0); // 已经对准目标
            }
        }

        // 确保导弹保持最大速度
        double current_speed = missile.velocity.length();
        Vector3 acceleration;

        if (current_speed < params.missileMaxSpeed * 0.9) {
            // 如果速度不够，添加切向加速度加速到最大速度
            Vector3 tangential_accel = toTarget.normalize() * (params.missileMaxSpeed - current_speed) / 0.1;
            acceleration = tangential_accel + turn_direction * a_n;
        }
        else {
            // 保持速度，只使用法向加速度转向
            acceleration = turn_direction * a_n;
        }

        return acceleration;
    }
}

// 释放诱饵逻辑
void SimulationSystem::releaseDecoy() {
    decoyReleased = true;
    decoy.position = aircraft.position;

    double alpha_air = atan2(aircraft.velocity.z, aircraft.velocity.x);
    double V_A = aircraft.velocity.length();
    double V_B = params.speedRatio * V_A;

    double theta = params.azimuthAngle * M_PI / 180.0;
    double phi = params.elevationAngle * M_PI / 180.0;

    // 修正诱饵速度计算
    // 使用正确的坐标系转换
    double cos_alpha = cos(alpha_air);
    double sin_alpha = sin(alpha_air);
    double cos_phi = cos(phi);
    double sin_phi = sin(phi);
    double cos_theta = cos(theta);
    double sin_theta = sin(theta);

    // 在飞机机体坐标系中的速度分量
    double V_Bx_prime = -V_B * cos_phi * cos_theta;
    double V_By_prime = V_B * cos_phi * sin_theta;
    double V_Bz_prime = V_B * sin_phi;

    // 转换到全局坐标系
    decoy.velocity.x = V_Bx_prime * cos_alpha - V_By_prime * sin_alpha;
    decoy.velocity.y = V_Bx_prime * sin_alpha + V_By_prime * cos_alpha;
    decoy.velocity.z = V_Bz_prime;

    // 加上飞机的速度
    decoy.velocity = decoy.velocity + aircraft.velocity;
}

// 诱饵状态更新
void SimulationSystem::updateDecoy(double t, double dt) {
    // 使用RK4更新诱饵状态
    auto accelFunc = [this](double time, const State& state) {
        double dragFactor = -0.5 * params.airDensity * params.decoyArea * params.decoyDragCoeff / params.decoyMass;
        double speed = state.velocity.length();
        if (speed < 1e-6) return Vector3(0, 0, -9.8);

        Vector3 dragAccel = state.velocity.normalize() * (dragFactor * speed * speed);
        return dragAccel + Vector3(0, 0, -9.8); // 重力 + 阻力
        };

    decoy = rk4Integrate(decoy, t, dt, accelFunc);
}

/**
 * 函数功能：RK4积分算法（数值积分，用于更新物体运动状态）
 * 参数说明：
 * - current-当前物体状态（位置、速度、加速度）；
 * - t-当前时间；
 * - dt-积分步长；
 * - accelFunc-加速度计算函数（不同物体/阶段的加速度逻辑不同，通过回调函数注入）；
 * 返回值：积分后的物体状态（更新后的位置、速度、加速度）
 * 核心优势：四阶精度，数值稳定性高，适合仿真系统的运动计算
 * 逻辑步骤：
 * 1. 定义导数结构体（速度dx、加速度dv）；
 * 2. 计算4个中间导数k1~k4（基于当前状态、中间状态的加速度）；
 * 3. 加权平均k1~k4，得到位置和速度的变化量；
 * 4. 数值稳定性处理：限制位置和速度最大值，避免数值爆炸；
 * 5. 若数值不稳定（变化量过大），降级为欧拉方法（保守积分）。
 */
// 在 rk4Integrate 方法中添加严格的数值检查
State SimulationSystem::rk4Integrate(const State& current, double t, double dt,
    std::function<Vector3(double, const State&)> accelFunc) {

    struct Derivative {
        Vector3 dx; // 速度
        Vector3 dv; // 加速度
    };

    // 评估函数：基于当前状态和导数，计算dt时间后的中间状态
    auto evaluate = [&](const State& initial, double t, double dt, const Derivative& d) -> State {
        State state;
        state.position = initial.position + d.dx * dt;
        state.velocity = initial.velocity + d.dv * dt;

        // 添加位置和速度限制，防止数值爆炸
        const double MAX_POSITION = 1e8;
        const double MAX_VELOCITY = 1e5;

        if (state.position.length() > MAX_POSITION) {
            state.position = state.position.normalize() * MAX_POSITION;
        }
        if (state.velocity.length() > MAX_VELOCITY) {
            state.velocity = state.velocity.normalize() * MAX_VELOCITY;
        }

        state.acceleration = accelFunc(t + dt, state);
        return state;
        };

    Derivative k1, k2, k3, k4;

    // k1
    k1.dx = current.velocity;
    k1.dv = accelFunc(t, current);

    // k2
    State state2 = evaluate(current, t, dt * 0.5, k1);
    k2.dx = state2.velocity;
    k2.dv = accelFunc(t + dt * 0.5, state2);

    // k3
    State state3 = evaluate(current, t, dt * 0.5, k2);
    k3.dx = state3.velocity;
    k3.dv = accelFunc(t + dt * 0.5, state3);

    // k4
    State state4 = evaluate(current, t, dt, k3);
    k4.dx = state4.velocity;
    k4.dv = accelFunc(t + dt, state4);

    // 组合结果 - 增强数值稳定性
    State result;
    Vector3 velocity_change = (k1.dv + k2.dv * 2 + k3.dv * 2 + k4.dv) * (dt / 6);
    Vector3 position_change = (k1.dx + k2.dx * 2 + k3.dx * 2 + k4.dx) * (dt / 6);

    // 更严格的数值检查
    if (velocity_change.length() < 1e6 && position_change.length() < 1e6) {
        result.velocity = current.velocity + velocity_change;
        result.position = current.position + position_change;
    }
    else {
        // 数值不稳定时使用更保守的欧拉方法
        result.velocity = current.velocity + k1.dv * dt * 0.5;
        result.position = current.position + k1.dx * dt * 0.5;
     /*   std::cout << "警告: 检测到数值不稳定，已启用保守积分模式" << std::endl;*/
    }

    // 最终限制检查
    if (result.position.length() > 1e8) {
        result.position = result.position.normalize() * 1e8;
    }
    if (result.velocity.length() > 1e5) {
        result.velocity = result.velocity.normalize() * 1e5;
    }

    result.acceleration = accelFunc(t + dt, result);
    return result;
}

/**
 * 函数功能：检查导弹引爆条件（核心判定逻辑）
 * 返回值：true-满足引爆条件，false-不满足
 * 逻辑说明：
 * 1. 确定引爆判断目标：诱饵有效时，判断导弹与中点的距离；否则判断与飞机的距离；
 * 2. 引爆触发条件：导弹与目标的距离＜触发半径（params.triggerRadius）；
 * 3. 杀伤判定：触发引爆后，判断导弹与飞机的距离是否＞杀伤半径（params.killRadius），
 *    若＞则飞机存活，否则飞机被摧毁；
 * 核心逻辑：触发半径＞杀伤半径，模拟导弹近炸引信的物理逻辑（先触发，再判断杀伤范围）。
 */
bool SimulationSystem::checkDetonation() {
    double distanceToTarget;
    Vector3 detonationPoint;

    if (decoyReleased && currentTime < params.decoyReleaseTime + params.decoyLifetime) {
        // 使用中点E的距离判断引爆
        Vector3 midpoint = getMidpointPosition();
        distanceToTarget = (missile.position - midpoint).length();
        detonationPoint = midpoint;
    }
    else {
        // 使用飞机A的距离判断引爆
        distanceToTarget = (missile.position - aircraft.position).length();
        detonationPoint = aircraft.position;
    }

    // 引爆判断逻辑
    if (distanceToTarget < params.triggerRadius) {
        // 使用飞机A的实际距离判断杀伤
        double distanceToAircraft = (missile.position - aircraft.position).length();
        aircraftSurvived = (distanceToAircraft > params.killRadius);
        return true;
    }

    return false;
}