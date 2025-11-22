/**
 * 软件名称：Aircraft-Decoy-Missile Simulation System（飞机—诱饵—导弹三方对抗仿真软件）
 * 版本号：V1.0
 * 著作权人：白强、陈赛楠、张恒
 * 开发完成日期：2025
 * 版权声明：©2025 著作权人所有，未经授权不得复制、传播或修改
 * 文件功能：程序入口，初始化可视化模块、GLUT回调函数，启动仿真主循环
 */


#define _USE_MATH_DEFINES
#include <cmath>
#include <iostream>
#include <cstdlib>
#include "Visualizer.h"   //可视化模块头文件（自主开发核心模块）
#include "version.h" //版本信息头文件

 // Windows系统专属头文件（用于系统相关操作）
#ifdef _WIN32
#include <windows.h>
#endif

// 全局可视化对象指针（用于GLUT回调函数访问）
Visualizer* g_Visualizer = nullptr;

/**
 * 函数功能：GLUT显示回调函数，触发场景渲染
 * 逻辑说明：调用Visualizer的render方法，绘制仿真场景、UI界面及所有元素
 */
void display() {
    if (g_Visualizer) g_Visualizer->render();
}

/**
 * 函数功能：GLUT空闲回调函数，处理仿真更新
 * 逻辑说明：当程序空闲时，调用Visualizer的update方法，更新仿真状态（如物体位置、参数变化）
 */
void idle() {
    if (g_Visualizer) g_Visualizer->update();
}

/**
 * 函数功能：GLUT键盘输入回调函数
 * 参数说明：key-按下的键盘字符，x/y-鼠标当前坐标
 * 逻辑说明：将键盘输入事件传递给Visualizer的输入处理方法，支持快捷键操作（如启动/暂停、退出）
 */
void keyboard(unsigned char key, int x, int y) {
    if (g_Visualizer) g_Visualizer->handleInput(key, x, y);
}

/**
 * 函数功能：GLUT特殊键（如方向键）输入回调函数
 * 参数说明：key-特殊键标识，x/y-鼠标当前坐标
 * 逻辑说明：处理方向键、功能键等特殊输入，传递给可视化模块
 */
void special(int key, int x, int y) {
    if (g_Visualizer) g_Visualizer->handleSpecialInput(key, x, y);
}

/**
 * 函数功能：GLUT鼠标点击回调函数
 * 参数说明：button-鼠标按键（左键/右键），state-按键状态（按下/释放），x/y-鼠标坐标
 * 逻辑说明：处理鼠标点击事件（如旋转视角、缩放距离），传递给可视化模块
 */
void mouse(int button, int state, int x, int y) {
    if (g_Visualizer) g_Visualizer->handleMouse(button, state, x, y);
}

/**
 * 函数功能：GLUT鼠标拖动回调函数
 * 参数说明：x/y-鼠标拖动后的坐标
 * 逻辑说明：处理鼠标拖动事件（如旋转场景、调整视角），传递给可视化模块
 */
void motion(int x, int y) {
    if (g_Visualizer) g_Visualizer->handleMouseMotion(x, y);
}

/**
 * 函数功能：GLUT窗口重塑回调函数
 * 参数说明：width-新窗口宽度，height-新窗口高度
 * 逻辑说明：处理窗口大小变化，调整视口和投影矩阵，传递给可视化模块
 */
void reshape(int width, int height) {
    if (g_Visualizer) g_Visualizer->handleReshape(width, height);
}

/**
 * 函数功能：程序退出清理函数
 * 逻辑说明：释放全局可视化对象，输出退出信息
 */
void cleanup() {
    if (g_Visualizer) {
        delete g_Visualizer;
        g_Visualizer = nullptr;
    }
    std::cout << SOFTWARE_NAME << " V" << VERSION_STRING << " 已安全退出" << std::endl;
}

/**
 * 函数功能：程序主函数，核心入口逻辑
 * 参数说明：argc-命令行参数个数，argv-命令行参数数组
 * 返回值：0-正常退出，-1-初始化失败
 * 逻辑步骤：
 * 1. 输出版本信息（软件名称、版本、编译时间、著作权人）；
 * 2. 初始化可视化模块，注册GLUT回调函数；
 * 3. 启动GLUT主循环，持续处理事件和仿真更新；
 * 4. 异常捕获：若初始化失败，输出错误信息并返回-1；
 * 5. 退出时调用cleanup函数释放资源。
 */
int main(int argc, char** argv) {
    // 显示版本信息
    std::cout << "==========================================" << std::endl;
    std::cout << SOFTWARE_NAME << " V" << VERSION_STRING << std::endl;
    std::cout << "Build Date: " << getBuildDate() << " " << getBuildTime() << std::endl;
    std::cout << "Copyright: " << DEVELOPER << " " << COPYRIGHT_YEAR << std::endl;
    std::cout << "==========================================" << std::endl;

    // 初始化可视化对象（核心模块实例化）
    try {
        g_Visualizer = new Visualizer();
        g_Visualizer->initialize(argc, argv);

        // 设置GLUT回调函数
        glutDisplayFunc(display);
        glutIdleFunc(idle);
        glutKeyboardFunc(keyboard);
        glutSpecialFunc(special);
        glutMouseFunc(mouse);
        glutMotionFunc(motion);
        glutReshapeFunc(reshape);

        // 设置退出清理函数
        atexit(cleanup);

        glutMainLoop();
    }
    // 捕获初始化异常，输出错误信息并返回失败状态
    catch (const std::exception& e) {
        std::cerr << "Program initialization failed: " << e.what() << std::endl;
        return -1;
    }

    return 0;  // 正常退出
}