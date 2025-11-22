#include "version.h"
#include <string>

/**
 * 函数功能：获取软件版本号
 * 返回值：版本号字符串（如"1.0.0"）
 * 逻辑说明：返回version.h中定义的VERSION_STRING常量，确保版本信息统一维护
 */
const char* getVersionString() {
    return VERSION_STRING;
}

/**
 * 函数功能：获取软件中文名称
 * 返回值：软件中文名称字符串
 * 逻辑说明：返回version.h中定义的SOFTWARE_NAME常量，用于界面显示和版权声明
 */
const char* getSoftwareName() {
    return SOFTWARE_NAME;
}

/**
 * 函数功能：获取软件开发者信息
 * 返回值：开发者名称字符串
 * 逻辑说明：返回version.h中定义的DEVELOPER常量，便于版权和开发者信息展示
 */
const char* getDeveloper() {
    return DEVELOPER;
}

/**
 * 函数功能：获取软件版权年份
 * 返回值：版权年份字符串
 * 逻辑说明：返回version.h中定义的COPYRIGHT_YEAR常量，便于版权信息展示
 */
const char* getCopyrightYear() {
    return COPYRIGHT_YEAR;
}
