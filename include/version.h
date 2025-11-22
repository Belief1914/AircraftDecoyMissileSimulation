#ifndef VERSION_H
#define VERSION_H

#include <string>

constexpr const char* COPYRIGHT_YEAR = "2025";
constexpr const char* DEVELOPER = "白强、陈赛楠、张恒";
constexpr const char* SOFTWARE_NAME = "Aircraft-Decoy-Missile Simulation System";
constexpr const char* SOFTWARE_NAME_EN = "Aircraft-Decoy-Missile Simulation System";
constexpr const char* VERSION_STRING = "1.0.0";

// 构建日期和时间函数
inline std::string getBuildDate() {
    return std::string(__DATE__);
}

inline std::string getBuildTime() {
    return std::string(__TIME__);
}

#endif // VERSION_H