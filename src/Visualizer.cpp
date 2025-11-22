#include "Visualizer.h"
#include "version.h"
#include <iostream>
#include <cstdio>

/**
 * 构造函数：初始化可视化模块状态
 * 逻辑说明：
 * 1. 初始化视角参数（旋转角度、观察距离）；
 * 2. 初始化显示开关（网格、轨迹、自动旋转等默认开启/关闭）；
 * 3. 初始化仿真参数（默认参数、待生效参数）；
 * 4. 初始化输入缓冲区（存储UI输入的参数值）；
 * 核心：确保所有状态变量有默认值，避免未初始化导致的异常。
 */
Visualizer::Visualizer() : viewRotationX(0.0f), viewRotationY(0.0f), viewDistance(50000.0f),
showGrid(true), showTrajectories(true), autoRotate(false), showMidpoint(true),
isRunning(false), singleStep(false),
mouseX(0), mouseY(0), mouseLeftDown(false), mouseRightDown(false),
windowWidth(1200), windowHeight(800),
pendingChanges(false), uiInitialized(false) {
    params = SimulationParameters();  // 初始化默认仿真参数
    pendingParams = params;  // 待生效参数=默认参数（未修改时）
    // 初始化输入缓冲区
    initInputBuffers();
}
/**
 * 函数功能：初始化可视化模块（GLUT+ImGui+OpenGL）
 * 参数说明：argc-命令行参数个数，argv-命令行参数数组
 * 逻辑步骤：
 * 1. 初始化GLUT（窗口模式、大小、标题）；
 * 2. 初始化ImGui（上下文、字体、IO配置、样式）；
 * 3. 初始化OpenGL（启用深度测试、光照、颜色材质，确保3D渲染效果）；
 * 4. 初始化仿真系统（传入默认参数）；
 * 核心：完成图形化依赖库的初始化，为后续渲染和交互打基础。
 */
void Visualizer::initialize(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(windowWidth, windowHeight);
    glutCreateWindow("Aircraft-Decoy-Missile Simulation System");

    // 初始化ImGUI
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();

    // 设置中文字体 
    io.Fonts->AddFontDefault();

    // 手动设置显示尺寸
    io.DisplaySize = ImVec2((float)windowWidth, (float)windowHeight);
    io.DisplayFramebufferScale = ImVec2(1.0f, 1.0f);

    // 禁用ini文件保存，避免文件操作问题
    io.IniFilename = nullptr;

    // 配置ImGui为更好的交互体验
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    ImGui_ImplGLUT_Init();
    ImGui_ImplOpenGL2_Init();

    // 优化ImGui样式和交互
    setupImGuiStyle();

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);

    simulator.initialize(params);
    uiInitialized = true;
}

/**
 * 函数功能：渲染场景和UI（GLUT显示回调函数调用）
 * 逻辑步骤：
 * 1. 清空颜色缓冲区和深度缓冲区（避免上一帧残留）；
 * 2. 设置相机视角（观察位置、目标点、_up向量）；
 * 3. 渲染3D场景（网格、坐标系、物体、轨迹、爆炸效果）；
 * 4. 渲染ImGui UI（控制面板、参数配置、状态显示）；
 * 5. 交换双缓冲（显示当前帧，隐藏下一帧绘制，避免闪烁）；
 * 核心：按“场景→UI”的顺序渲染，确保UI在场景上方显示，交互正常。
 */
void Visualizer::render() {
    // 应用背景颜色
    glClearColor(backgroundColor[0], backgroundColor[1], backgroundColor[2], 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    // 设置相机 - 正确的坐标系，Z轴为竖直轴
    gluLookAt(viewDistance, viewDistance, viewDistance, 0, 0, 0, 0, 0, 1);
    glRotatef(viewRotationX, 1, 0, 0);
    glRotatef(viewRotationY, 0, 0, 1);

    renderScene();

    // 正确的 ImGui 渲染顺序
    ImGui_ImplOpenGL2_NewFrame();
    ImGui_ImplGLUT_NewFrame();

    // 在调用 NewFrame 之前确保 DisplaySize 有效
    ImGuiIO& io = ImGui::GetIO();
    if (io.DisplaySize.x <= 0 || io.DisplaySize.y <= 0) {
        io.DisplaySize = ImVec2((float)windowWidth, (float)windowHeight);
    }

    ImGui::NewFrame();
    renderUI();
    ImGui::Render();
    ImGui_ImplOpenGL2_RenderDrawData(ImGui::GetDrawData());

    glutSwapBuffers();
}

/**
 * 函数功能：更新仿真状态（GLUT空闲回调函数调用）
 * 逻辑说明：
 * 1. 处理参数更新（若参数已修改且仿真未运行，应用新参数）；
 * 2. 若仿真处于运行状态或单步模式，执行仿真单步更新（调用simulator.step()）；
 * 3. 若开启自动旋转，更新视角旋转角度（Y轴缓慢旋转）；
 * 4. 触发GLUT重绘（更新屏幕显示）；
 * 核心：持续监听仿真状态和参数变化，驱动仿真流程推进。
 */
void Visualizer::update() {
    // 处理参数更新
    handleParameterUpdates();

    // 运行中或单步模式，执行仿真更新
    if (isRunning || singleStep) {
        simulator.step();
        singleStep = false;
        glutPostRedisplay();
    }

	// 自动旋转视角
    if (autoRotate) {
        viewRotationY += 0.5f;
        if (viewRotationY > 360.0f) viewRotationY -= 360.0f;
        glutPostRedisplay();
    }
}

// 键盘处理
void Visualizer::handleInput(unsigned char key, int x, int y) {
    // 首先传递给 ImGui 处理
    ImGui_ImplGLUT_KeyboardFunc(key, x, y);

    // 如果ImGui想要捕获键盘事件，则直接返回
    ImGuiIO& io = ImGui::GetIO();
    if (io.WantCaptureKeyboard) return;

    switch (key) {
    case ' ': // 空格键切换运行状态
        isRunning = !isRunning;
        glutPostRedisplay();
        break;
    case 'r': case 'R': // 重置仿真
        resetSimulation();
        glutPostRedisplay();
        break;
    case 'g': case 'G': // 切换网格显示
        showGrid = !showGrid;
        glutPostRedisplay();
        break;
    case 't': case 'T': // 切换轨迹显示
        showTrajectories = !showTrajectories;
        glutPostRedisplay();
        break;
    case 'm': case 'M': // 切换中点显示
        showMidpoint = !showMidpoint;
        glutPostRedisplay();
        break;
    case 'a': case 'A': // 切换自动旋转
        autoRotate = !autoRotate;
        glutPostRedisplay();
        break;
    case 27: // ESC键退出
        exit(0);
        break;
    default:
        break;
    }
}

void Visualizer::handleSpecialInput(int key, int x, int y) {
    ImGui_ImplGLUT_SpecialFunc(key, x, y);
}

//鼠标处理
void Visualizer::handleMouse(int button, int state, int x, int y) {
    // 首先检查ImGui是否要捕获鼠标事件
    ImGui_ImplGLUT_MouseFunc(button, state, x, y);
    ImGuiIO& io = ImGui::GetIO();

    // 如果ImGui想要捕获事件，则直接返回
    if (io.WantCaptureMouse) return;

    mouseX = x;
    mouseY = y;

    if (button == GLUT_LEFT_BUTTON) {
        mouseLeftDown = (state == GLUT_DOWN);
    }
    else if (button == GLUT_RIGHT_BUTTON) {
        mouseRightDown = (state == GLUT_DOWN);
    }

    glutPostRedisplay();
}


void Visualizer::handleMouseMotion(int x, int y) {
    // 首先检查ImGui是否要捕获鼠标事件
    ImGui_ImplGLUT_MotionFunc(x, y);
    ImGuiIO& io = ImGui::GetIO();

    // 如果ImGui想要捕获事件，则直接返回
    if (io.WantCaptureMouse) return;

    if (mouseLeftDown) {
        viewRotationY += (x - mouseX) * 0.5f;
        viewRotationX += (y - mouseY) * 0.5f;

        // 限制旋转角度范围
        viewRotationX = std::max(-180.0f, std::min(180.0f, viewRotationX));
        viewRotationY = std::max(-180.0f, std::min(180.0f, viewRotationY));

        glutPostRedisplay();
    }
    else if (mouseRightDown) {
        viewDistance += (y - mouseY) * 10.0f;
        viewDistance = std::max(1000.0f, std::min(200000.0f, viewDistance));
        glutPostRedisplay();
    }

    mouseX = x;
    mouseY = y;
}

void Visualizer::handleReshape(int width, int height) {
    windowWidth = width;
    windowHeight = height;

    glViewport(0, 0, width, height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0, (double)width / height, 1.0, 500000.0);
    glMatrixMode(GL_MODELVIEW);

    // 更新 ImGui 的显示尺寸
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2((float)width, (float)height);

    glutPostRedisplay();
}

void Visualizer::initInputBuffers() {
    // 初始化所有输入缓冲区
    sprintf_s(inputBuffers["missile_x"], "%.0f", params.missileInitialPos.x);
    sprintf_s(inputBuffers["missile_y"], "%.0f", params.missileInitialPos.y);
    sprintf_s(inputBuffers["missile_z"], "%.0f", params.missileInitialPos.z);
    sprintf_s(inputBuffers["aircraft_x"], "%.0f", params.aircraftInitialPos.x);
    sprintf_s(inputBuffers["aircraft_y"], "%.0f", params.aircraftInitialPos.y);
    sprintf_s(inputBuffers["aircraft_z"], "%.0f", params.aircraftInitialPos.z);
    sprintf_s(inputBuffers["aircraft_speed"], "%.1f", params.aircraftInitialSpeed);
    sprintf_s(inputBuffers["release_time"], "%.1f", params.decoyReleaseTime);
    sprintf_s(inputBuffers["kill_radius"], "%.1f", params.killRadius);
    sprintf_s(inputBuffers["trigger_radius"], "%.1f", params.triggerRadius);
    sprintf_s(inputBuffers["missile_speed"], "%.0f", params.missileMaxSpeed);
    sprintf_s(inputBuffers["boost_time"], "%.1f", params.missileBoostTime);
    sprintf_s(inputBuffers["speed_ratio"], "%.1f", params.speedRatio);
    sprintf_s(inputBuffers["azimuth"], "%.1f", params.azimuthAngle);
    sprintf_s(inputBuffers["elevation"], "%.1f", params.elevationAngle);
    sprintf_s(inputBuffers["decoy_lifetime"], "%.1f", params.decoyLifetime);
    sprintf_s(inputBuffers["decoy_mass"], "%.1f", params.decoyMass);
    sprintf_s(inputBuffers["decoy_area"], "%.3f", params.decoyArea);
    sprintf_s(inputBuffers["drag_coeff"], "%.2f", params.decoyDragCoeff);
    sprintf_s(inputBuffers["air_density"], "%.3f", params.airDensity);
    sprintf_s(inputBuffers["simulation_step"], "%.3f", params.simulationStep);
}

void Visualizer::setupImGuiStyle() {
    // 使用浅色主题作为基础
    ImGui::StyleColorsLight();

    ImGuiStyle& style = ImGui::GetStyle();
    ImVec4* colors = style.Colors;

    // 优化样式以提高可读性和交互性
    style.WindowPadding = ImVec2(8, 8);
    style.FramePadding = ImVec2(6, 4);
    style.ItemSpacing = ImVec2(6, 4);
    style.ItemInnerSpacing = ImVec2(4, 4);
    style.IndentSpacing = 20.0f;
    style.ScrollbarSize = 16.0f;
    style.GrabMinSize = 12.0f;


    style.WindowBorderSize = 1.0f;
    style.ChildBorderSize = 1.0f;
    style.PopupBorderSize = 1.0f;
    style.FrameBorderSize = 1.0f;  // 增加边框大小以提高可见性
    style.TabBorderSize = 1.0f;


    style.WindowRounding = 4.0f;
    style.ChildRounding = 4.0f;
    style.FrameRounding = 3.0f;
    style.PopupRounding = 4.0f;
    style.ScrollbarRounding = 4.0f;
    style.GrabRounding = 3.0f;
    style.TabRounding = 3.0f;


    // 白色主题颜色设置
    colors[ImGuiCol_Text] = ImVec4(0.10f, 0.10f, 0.10f, 1.00f);  // 深灰色文本
    colors[ImGuiCol_TextDisabled] = ImVec4(0.60f, 0.60f, 0.60f, 1.00f);


    // 窗口背景 - 浅灰色
    colors[ImGuiCol_WindowBg] = ImVec4(0.94f, 0.94f, 0.94f, 1.00f);
    colors[ImGuiCol_ChildBg] = ImVec4(0.96f, 0.96f, 0.96f, 1.00f);
    colors[ImGuiCol_PopupBg] = ImVec4(0.98f, 0.98f, 0.98f, 1.00f);

    // 边框 - 浅灰色
    colors[ImGuiCol_Border] = ImVec4(0.70f, 0.70f, 0.70f, 0.50f);
    colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);

    // 框架背景
    colors[ImGuiCol_FrameBg] = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.90f, 0.90f, 0.90f, 0.40f);
    colors[ImGuiCol_FrameBgActive] = ImVec4(0.80f, 0.80f, 0.80f, 0.40f);

    // 标题栏
    colors[ImGuiCol_TitleBg] = ImVec4(0.85f, 0.85f, 0.85f, 1.00f);
    colors[ImGuiCol_TitleBgActive] = ImVec4(0.82f, 0.82f, 0.82f, 1.00f);
    colors[ImGuiCol_TitleBgCollapsed] = ImVec4(1.00f, 1.00f, 1.00f, 0.51f);

    // 菜单栏
    colors[ImGuiCol_MenuBarBg] = ImVec4(0.86f, 0.86f, 0.86f, 1.00f);

    // 滚动条
    colors[ImGuiCol_ScrollbarBg] = ImVec4(0.98f, 0.98f, 0.98f, 0.53f);
    colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.69f, 0.69f, 0.69f, 1.00f);
    colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.59f, 0.59f, 0.59f, 1.00f);
    colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.49f, 0.49f, 0.49f, 1.00f);

    // 复选框
    colors[ImGuiCol_CheckMark] = ImVec4(0.26f, 0.59f, 0.98f, 1.00f);

    // 滑块
    colors[ImGuiCol_SliderGrab] = ImVec4(0.24f, 0.52f, 0.88f, 1.00f);
    colors[ImGuiCol_SliderGrabActive] = ImVec4(0.26f, 0.59f, 0.98f, 1.00f);

    // 按钮
    colors[ImGuiCol_Button] = ImVec4(0.26f, 0.59f, 0.98f, 0.40f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(0.26f, 0.59f, 0.98f, 1.00f);
    colors[ImGuiCol_ButtonActive] = ImVec4(0.06f, 0.53f, 0.98f, 1.00f);

    // 页签
    colors[ImGuiCol_Header] = ImVec4(0.26f, 0.59f, 0.98f, 0.31f);
    colors[ImGuiCol_HeaderHovered] = ImVec4(0.26f, 0.59f, 0.98f, 0.80f);
    colors[ImGuiCol_HeaderActive] = ImVec4(0.26f, 0.59f, 0.98f, 1.00f);

    // 分隔符
    colors[ImGuiCol_Separator] = ImVec4(0.39f, 0.39f, 0.39f, 1.00f);
    colors[ImGuiCol_SeparatorHovered] = ImVec4(0.26f, 0.59f, 0.98f, 0.78f);
    colors[ImGuiCol_SeparatorActive] = ImVec4(0.26f, 0.59f, 0.98f, 1.00f);

    // 调整手柄
    colors[ImGuiCol_ResizeGrip] = ImVec4(1.00f, 1.00f, 1.00f, 0.00f);
    colors[ImGuiCol_ResizeGripHovered] = ImVec4(0.26f, 0.59f, 0.98f, 0.67f);
    colors[ImGuiCol_ResizeGripActive] = ImVec4(0.26f, 0.59f, 0.98f, 0.95f);

    // 页签
    colors[ImGuiCol_Tab] = ImVec4(0.76f, 0.80f, 0.84f, 0.93f);
    colors[ImGuiCol_TabHovered] = ImVec4(0.26f, 0.59f, 0.98f, 0.80f);
    colors[ImGuiCol_TabSelected] = ImVec4(0.60f, 0.73f, 0.88f, 1.00f);
    colors[ImGuiCol_TabDimmed] = ImVec4(0.92f, 0.93f, 0.94f, 0.99f);
    colors[ImGuiCol_TabDimmedSelected] = ImVec4(0.74f, 0.82f, 0.91f, 1.00f);

    // 绘图
    colors[ImGuiCol_PlotLines] = ImVec4(0.39f, 0.39f, 0.39f, 1.00f);
    colors[ImGuiCol_PlotLinesHovered] = ImVec4(1.00f, 0.43f, 0.35f, 1.00f);
    colors[ImGuiCol_PlotHistogram] = ImVec4(0.90f, 0.70f, 0.00f, 1.00f);
    colors[ImGuiCol_PlotHistogramHovered] = ImVec4(1.00f, 0.60f, 0.00f, 1.00f);

    // 表格
    colors[ImGuiCol_TableHeaderBg] = ImVec4(0.78f, 0.87f, 0.98f, 1.00f);
    colors[ImGuiCol_TableBorderStrong] = ImVec4(0.57f, 0.57f, 0.64f, 1.00f);
    colors[ImGuiCol_TableBorderLight] = ImVec4(0.68f, 0.68f, 0.74f, 1.00f);
    colors[ImGuiCol_TableRowBg] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    colors[ImGuiCol_TableRowBgAlt] = ImVec4(1.00f, 1.00f, 1.00f, 0.06f);

    // 拖拽目标
    colors[ImGuiCol_DragDropTarget] = ImVec4(1.00f, 1.00f, 0.00f, 0.90f);

    // 导航高亮
    colors[ImGuiCol_NavCursor] = ImVec4(0.26f, 0.59f, 0.98f, 1.00f);
    colors[ImGuiCol_NavWindowingHighlight] = ImVec4(1.00f, 1.00f, 1.00f, 0.70f);
    colors[ImGuiCol_NavWindowingDimBg] = ImVec4(0.80f, 0.80f, 0.80f, 0.20f);

    // 模态窗口遮罩
    colors[ImGuiCol_ModalWindowDimBg] = ImVec4(0.80f, 0.80f, 0.80f, 0.35f);
}


void Visualizer::resetSimulation() {
    simulator.initialize(params);
    isRunning = false;
    pendingChanges = false;
}

void Visualizer::applyParameters() {
    // 参数验证
    if (pendingParams.missileBoostTime >= pendingParams.decoyReleaseTime) {
        std::cout << "警告: 导弹助推时间 t_1 必须小于诱饵释放时间 t_0" << std::endl;
        // 自动调整以避免错误
        pendingParams.missileBoostTime = pendingParams.decoyReleaseTime - 1.0;
    }

    // 确保步长合理
    pendingParams.simulationStep = std::max(0.001, std::min(1.0, pendingParams.simulationStep));

    params = pendingParams;
    resetSimulation();
    pendingChanges = false;

    std::cout << "参数已应用" << std::endl;
}

void Visualizer::handleParameterUpdates() {
    if (pendingChanges && !isRunning) {
        applyParameters();
    }
}

bool Visualizer::stableInputDouble(const char* label, double* value, double min_val, double max_val,
    double step, double step_fast, const char* format, const char* buffer_key) {
    bool changed = false;

    if (!uiInitialized) return false;

    // 确保值在合理范围内
    *value = std::max(min_val, std::min(max_val, *value));

    ImGui::PushID(label);

    // 第一行：标签和输入框
    ImGui::Text("%s", label);
    ImGui::SameLine();

    // 输入框 - 设置固定宽度确保布局稳定
    ImGui::SetNextItemWidth(120);

    // 使用缓冲输入避免直接修改值
    static char input_buffer[64];
    snprintf(input_buffer, sizeof(input_buffer), format, *value);

    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(4, 4));
    if (ImGui::InputText("##input", input_buffer, sizeof(input_buffer),
        ImGuiInputTextFlags_CharsDecimal | ImGuiInputTextFlags_EnterReturnsTrue)) {

        // 解析输入值
        double new_value = *value;
        if (sscanf(input_buffer, "%lf", &new_value) == 1) {
            new_value = std::max(min_val, std::min(max_val, new_value));
            if (new_value != *value) {
                *value = new_value;
                changed = true;
                pendingChanges = true;
            }
        }
    }
    ImGui::PopStyleVar();

    // 第二行：滑块和步进按钮
    ImGui::SetNextItemWidth(200);
    float slider_value = (float)*value;
    if (ImGui::SliderFloat("##slider", &slider_value, (float)min_val, (float)max_val, format)) {
        *value = slider_value;
        changed = true;
        pendingChanges = true;
    }

    // 步进按钮
    ImGui::SameLine();
    if (ImGui::Button("-##decr")) {
        *value = std::max(min_val, *value - step);
        changed = true;
        pendingChanges = true;
    }
    ImGui::SameLine();
    if (ImGui::Button("+##incr")) {
        *value = std::min(max_val, *value + step);
        changed = true;
        pendingChanges = true;
    }
    // 工具提示
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("%s\n范围: [%.3f, %.3f]\n当前值: %.3f", label, min_val, max_val, *value);
    }

    ImGui::PopID();
    return changed;
}

bool Visualizer::improvedInputDouble(const char* label, double* value, double step, double step_fast,
    const char* format, const char* buffer_key,
    double min_val, double max_val) {
    return stableInputDouble(label, value, min_val, max_val, step, step_fast, format, buffer_key);
}

void Visualizer::renderScene() {
    GLfloat lightPos[] = { 100000.0f, 100000.0f, 100000.0f, 1.0f };
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);

    // 设置更亮的灯光以适应白色背景
    GLfloat lightColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    glLightfv(GL_LIGHT0, GL_DIFFUSE, lightColor);
    GLfloat ambientLight[] = { 0.6f, 0.6f, 0.6f, 1.0f };
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, ambientLight);

    if (showGrid) {
        renderGrid();
    }

    renderCoordinateSystem();

    if (showTrajectories) {
        // 使用更深的颜色确保在白色背景上可见
        renderTrajectory(simulator.getAircraftTrajectory(), Vector3(0.0f, 0.2f, 0.8f));  // 深蓝色
        renderTrajectory(simulator.getMissileTrajectory(), Vector3(0.8f, 0.1f, 0.1f));  // 深红色
        if (simulator.isDecoyReleased()) {
            renderTrajectory(simulator.getDecoyTrajectory(), Vector3(0.1f, 0.6f, 0.1f));  // 深绿色
        }
    }


    // 渲染中点E（如果正在追踪中点）
    if (showMidpoint && simulator.isTrackingMidpointNow()) {
        Vector3 midpoint = simulator.getMidpointPosition();
        renderObject(midpoint, Vector3(0.8f, 0.6f, 0.0f), 150.0f, false); // 深黄色中点
    }

    // 使用更深的颜色渲染物体
    renderObject(simulator.getAircraftState().position, Vector3(0.0f, 0.2f, 0.8f), 300.0f, true);  // 深蓝色飞机

    // 如果导弹未引爆，渲染导弹
    if (!simulator.isMissileDetonated()) {
        renderObject(simulator.getMissileState().position, Vector3(0.8f, 0.1f, 0.1f), 200.0f, false);  // 深红色导弹
    }

    if (simulator.isDecoyReleased()) {
        renderObject(simulator.getDecoyState().position, Vector3(0.1f, 0.6f, 0.1f), 200.0f, false);  // 深绿色诱饵
    }

    // 如果导弹引爆，渲染爆炸效果
    if (simulator.isSimulationEnded() && !simulator.didAircraftSurvive()) {
        renderExplosion(simulator.getMissileState().position, 300.0f);
    }
}

void Visualizer::renderGrid() {
    glDisable(GL_LIGHTING);
    glLineWidth(2.0f);
    int gridSize = 50000;
    int gridStep = 5000;

    // 使用深灰色网格线
    glColor3f(0.3f, 0.3f, 0.3f);

    glBegin(GL_LINES);

    // 在X-Y平面绘制网格（Z轴为竖直轴）
    for (int i = -gridSize; i <= gridSize; i += gridStep) {
        // X方向线
        glVertex3f(i, -gridSize, 0);
        glVertex3f(i, gridSize, 0);
        // Y方向线
        glVertex3f(-gridSize, i, 0);
        glVertex3f(gridSize, i, 0);
    }

    glEnd();
    glEnable(GL_LIGHTING);
}

void Visualizer::renderCoordinateSystem() {
    glDisable(GL_LIGHTING);
    glLineWidth(3.0f);

    // X轴 - 深红色
    glColor3f(0.7f, 0.0f, 0.0f);
    glBegin(GL_LINES);
    glVertex3f(0, 0, 0);
    glVertex3f(10000, 0, 0);
    glEnd();

    // Y轴 - 深绿色
    glColor3f(0.0f, 0.6f, 0.0f);
    glBegin(GL_LINES);
    glVertex3f(0, 0, 0);
    glVertex3f(0, 10000, 0);
    glEnd();

    // Z轴 - 深蓝色 (竖直轴)
    glColor3f(0.0f, 0.0f, 0.7f);
    glBegin(GL_LINES);
    glVertex3f(0, 0, 0);
    glVertex3f(0, 0, 10000);
    glEnd();

    glEnable(GL_LIGHTING);
}

void Visualizer::renderObject(const Vector3& pos, const Vector3& color, float size, bool isAircraft) {
    glPushMatrix();
    glTranslatef(pos.x, pos.y, pos.z);

    // 使用更饱和的颜色
    glColor3f(color.x, color.y, color.z);

    if (isAircraft) {
        glutSolidCone(size * 0.3, size, 10, 10);
    }
    else {
        glutSolidSphere(size, 10, 10);
    }

    glPopMatrix();
}

void Visualizer::renderTrajectory(const std::vector<Vector3>& trajectory, const Vector3& color) {
    if (trajectory.size() < 2) return;

    glDisable(GL_LIGHTING);

    // 使用更深的轨迹颜色
    glColor3f(color.x, color.y, color.z);
    glLineWidth(4.5f);  // 稍微加粗轨迹线

    glBegin(GL_LINE_STRIP);
    for (const auto& point : trajectory) {
        glVertex3f(point.x, point.y, point.z);
    }
    glEnd();

    glEnable(GL_LIGHTING);
}

void Visualizer::renderExplosion(const Vector3& pos, float size) {
    glPushMatrix();
    glTranslatef(pos.x, pos.y, pos.z);
    glDisable(GL_LIGHTING);

    // 使用更鲜艳的爆炸颜色
    glColor3f(0.9f, 0.4f, 0.1f);
    glutWireSphere(size, 8, 8);

    glEnable(GL_LIGHTING);
    glPopMatrix();
}

/**
 * 函数功能：渲染UI控制面板（核心交互界面）
 * 逻辑说明：
 * 1. 显示仿真状态（运行/暂停、参数是否修改、追踪目标）；
 * 2. 提供控制按钮（启动/暂停、单步、重置、应用参数）；
 * 3. 显示仿真结果（飞机存活/被摧毁，仅仿真结束后显示）；
 * 4. 提供UI开关（自动旋转、显示中点）；
 * 5. 提供参数配置标签页（初始条件、导弹参数、诱饵参数等）；
 * 6. 显示仿真实时信息（当前时间、阶段、距离）；
 * 核心：为用户提供“控制+配置+监控”的一体化界面，简化操作流程。
 */
void Visualizer::renderUI() {
    if (!uiInitialized) return;

    // 统一使用英文窗口，避免重复创建
    ImGui::SetNextWindowSize(ImVec2(450, 600), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Simulation Control Panel", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        // 状态指示器
        ImGui::Text("Status: ");
        ImGui::SameLine();
        ImGui::TextColored(isRunning ? ImVec4(0.0f, 0.6f, 0.0f, 1.0f) : ImVec4(0.8f, 0.5f, 0.0f, 1.0f),
            isRunning ? "RUNNING" : "PAUSED");

        // 控制按钮
        float buttonWidth = 120.0f;
        if (ImGui::Button("Start Simulation", ImVec2(buttonWidth, 0))) {
            if (pendingChanges) applyParameters();
            isRunning = true;
        }
        ImGui::SameLine();
        if (ImGui::Button("Pause Simulation", ImVec2(buttonWidth, 0))) isRunning = false;
        ImGui::SameLine();
        if (ImGui::Button("Single Step", ImVec2(buttonWidth, 0))) {
            if (pendingChanges) applyParameters();
            singleStep = true;
        }
        ImGui::SameLine();
        if (ImGui::Button("Reset Simulation", ImVec2(buttonWidth, 0))) resetSimulation();
        ImGui::SameLine();
        if (pendingChanges && ImGui::Button("Apply Parameters", ImVec2(buttonWidth, 0))) {
            applyParameters();
        }

        // 状态提示文本
        ImGui::SameLine();
        ImGui::TextColored(simulator.isTrackingMidpointNow() ? ImVec4(0.7f, 0.5f, 0.0f, 1.0f) : ImVec4(0.0f, 0.5f, 0.7f, 1.0f),
            simulator.isTrackingMidpointNow() ? "[TRACKING MIDPOINT]" : "[TRACKING AIRCRAFT]");
        if (simulator.isMissileDetonated()) {
            ImGui::SameLine();
            ImGui::TextColored(ImVec4(0.8f, 0.0f, 0.0f, 1.0f), "[MISSILE DETONATED]");
        }
        if (pendingParams.missileBoostTime >= pendingParams.decoyReleaseTime) {
            ImGui::TextColored(ImVec4(0.8f, 0.0f, 0.0f, 1.0f), "WARNING: t_1 must be less than t_0!");
        }

        // 仿真结果显示
        if (simulator.isSimulationEnded()) {
            ImGui::TextColored(simulator.didAircraftSurvive() ? ImVec4(0.0f, 0.6f, 0.0f, 1.0f) : ImVec4(0.8f, 0.0f, 0.0f, 1.0f),
                simulator.didAircraftSurvive() ? "RESULT: AIRCRAFT ESCAPED!" : "RESULT: AIRCRAFT DESTROYED!");
        }
        if (pendingChanges) {
            ImGui::SameLine();
            ImGui::TextColored(ImVec4(1, 0.5f, 0, 1), "[PARAMETERS CHANGED]");
        }

        // 界面控制选项
        ImGui::Checkbox("Auto Rotate", &autoRotate);
        ImGui::SameLine();
        ImGui::Checkbox("Show Midpoint", &showMidpoint);
        ImGui::Separator();

        // 参数标签页
        if (ImGui::BeginTabBar("Parameters")) {
            if (ImGui::BeginTabItem("Initial Conditions")) { renderInitialConditions(); ImGui::EndTabItem(); }
            if (ImGui::BeginTabItem("Missile Parameters")) { renderMissileParameters(); ImGui::EndTabItem(); }
            if (ImGui::BeginTabItem("Decoy Parameters")) { renderDecoyParameters(); ImGui::EndTabItem(); }
            if (ImGui::BeginTabItem("Environment")) { renderEnvironmentParameters(); ImGui::EndTabItem(); }
            if (ImGui::BeginTabItem("Simulation Settings")) { renderSimulationSettings(); ImGui::EndTabItem(); }
            if (ImGui::BeginTabItem("Display")) { renderDisplaySettings(); ImGui::EndTabItem(); }
            ImGui::EndTabBar();
        }

        // 仿真状态信息
        ImGui::Separator();
        ImGui::Text("Simulation Time: %.1f s", simulator.getCurrentTime());

        // 阶段指示
        const char* phase = "Normal Flight";
        if (!simulator.isDecoyReleased()) phase = "Preparing to Release Decoy";
        else if (simulator.getCurrentTime() < pendingParams.decoyReleaseTime + pendingParams.decoyLifetime) phase = "Decoy Active";
        else phase = "Decoy Expired";
        ImGui::Text("Phase: %s", phase);

        // 距离信息
        double distToMissile = (simulator.getAircraftState().position - simulator.getMissileState().position).length();
        ImGui::Text("Aircraft-Missile Distance: %.1f m", distToMissile);

        // 中点追踪信息
        if (simulator.isTrackingMidpointNow()) {
            Vector3 midpoint = simulator.getMidpointPosition();
            double distToMidpoint = (simulator.getMissileState().position - midpoint).length();
            ImGui::Text("Missile-Midpoint Distance: %.1f m", distToMidpoint);
            ImGui::Text("Trigger Radius: %.1f m", pendingParams.triggerRadius);
            if (distToMidpoint < pendingParams.triggerRadius) {
                ImGui::TextColored(ImVec4(1, 0, 0, 1), "MISSILE SHOULD DETONATE!");
            }
        }

        ImGui::End(); 
    }
}

void Visualizer::renderInitialConditions() {
    ImGui::Text("Missile Initial Position (X_C0, Y_C0, Z_C0):");
    improvedInputDouble("X_C0 (m)", &pendingParams.missileInitialPos.x, 100.0, 500.0, "%.0f", "missile_x", -100000, 100000);
    improvedInputDouble("Y_C0 (m)", &pendingParams.missileInitialPos.y, 100.0, 500.0, "%.0f", "missile_y", -100000, 100000);
    improvedInputDouble("Z_C0 (m)", &pendingParams.missileInitialPos.z, 100.0, 500.0, "%.0f", "missile_z", -100000, 100000);

    ImGui::Separator();

    ImGui::Text("Aircraft Initial Position (X_A0, Y_A0, Z_A0):");
    improvedInputDouble("X_A0 (m)", &pendingParams.aircraftInitialPos.x, 100.0, 500.0, "%.0f", "aircraft_x", -100000, 100000);
    improvedInputDouble("Y_A0 (m)", &pendingParams.aircraftInitialPos.y, 100.0, 500.0, "%.0f", "aircraft_y", -100000, 100000);
    improvedInputDouble("Z_A0 (m)", &pendingParams.aircraftInitialPos.z, 100.0, 500.0, "%.0f", "aircraft_z", -100000, 100000);

    // 计算并显示初始距离
    double initialDistance = sqrt(
        pow(pendingParams.missileInitialPos.x - pendingParams.aircraftInitialPos.x, 2) +
        pow(pendingParams.missileInitialPos.y - pendingParams.aircraftInitialPos.y, 2) +
        pow(pendingParams.missileInitialPos.z - pendingParams.aircraftInitialPos.z, 2)
    );
    ImGui::Text("Initial Distance R: %.2f m (Range: 5000-20000m)", initialDistance);

    improvedInputDouble("Aircraft Initial Speed V_A0 (m/s)", &pendingParams.aircraftInitialSpeed, 5.0, 10.0, "%.1f", "aircraft_speed", 0, 1000);
    improvedInputDouble("Phase 1 Duration t_0 (s)", &pendingParams.decoyReleaseTime, 0.5, 1.0, "%.1f", "release_time", 0, 100);
}

void Visualizer::renderMissileParameters() {
    improvedInputDouble("Kill Radius R_s (m)", &pendingParams.killRadius, 5.0, 10.0, "%.1f", "kill_radius", 1, 1000);
    improvedInputDouble("Trigger Radius R_b (m)", &pendingParams.triggerRadius, 5.0, 10.0, "%.1f", "trigger_radius", 1, 1000);
    improvedInputDouble("Max Speed V_Cmax (m/s)", &pendingParams.missileMaxSpeed, 10.0, 50.0, "%.0f", "missile_speed", 100, 2000);
    improvedInputDouble("Boost Time t_1 (s)", &pendingParams.missileBoostTime, 0.5, 1.0, "%.1f", "boost_time", 0.1, 100);

    // 检查 t_1 < t_0
    if (pendingParams.missileBoostTime >= pendingParams.decoyReleaseTime) {
        ImGui::TextColored(ImVec4(1, 0, 0, 1), "WARNING: t_1 must be less than t_0!");
    }
}

void Visualizer::renderDecoyParameters() {
    improvedInputDouble("Speed Ratio η", &pendingParams.speedRatio, 0.1, 0.5, "%.1f", "speed_ratio", 0.1, 10);
    improvedInputDouble("Azimuth Angle θ (°)", &pendingParams.azimuthAngle, 5.0, 10.0, "%.1f", "azimuth", -180, 180);
    improvedInputDouble("Elevation Angle φ (°)", &pendingParams.elevationAngle, 5.0, 10.0, "%.1f", "elevation", -90, 90);
    improvedInputDouble("Lifetime ΔtB (s)", &pendingParams.decoyLifetime, 1.0, 5.0, "%.1f", "decoy_lifetime", 0.1, 100);
    improvedInputDouble("Mass m_B (kg)", &pendingParams.decoyMass, 0.5, 1.0, "%.1f", "decoy_mass", 0.1, 100);
    improvedInputDouble("Frontal Area S (m?)", &pendingParams.decoyArea, 0.01, 0.05, "%.3f", "decoy_area", 0.001, 1);
    improvedInputDouble("Drag Coefficient C_DB", &pendingParams.decoyDragCoeff, 0.1, 0.2, "%.2f", "drag_coeff", 0.01, 2);
}

void Visualizer::renderEnvironmentParameters() {
    improvedInputDouble("Air Density ρ (kg/m?)", &pendingParams.airDensity, 0.01, 0.05, "%.3f", "air_density", 0.1, 10);
}

void Visualizer::renderSimulationSettings() {
    ImGui::Text("Simulation Step Size:");
    if (improvedInputDouble("Step Size (s)", &pendingParams.simulationStep, 0.01, 0.05, "%.3f", "simulation_step", 0.001, 1.0)) {
        // 限制步长在合理范围内
        pendingParams.simulationStep = std::max(0.001, std::min(1.0, pendingParams.simulationStep));
    }

    ImGui::Text("Smaller step sizes improve accuracy but slow down simulation.");
    ImGui::Text("Recommended range: 0.01 - 0.1 seconds");
}

void Visualizer::renderDisplaySettings() {
    ImGui::Checkbox("Show Grid", &showGrid);
    ImGui::Checkbox("Show Trajectories", &showTrajectories);

    ImGui::Separator();
    ImGui::Text("Background Color:");

    // 背景预设选择 - 白色主题的预设
    const char* backgroundPresets[] = {
        "White", "Light Gray", "Very Light Blue", "Custom"
    };

    if (ImGui::Combo("Preset", &backgroundPreset, backgroundPresets, IM_ARRAYSIZE(backgroundPresets))) {
        applyBackgroundPreset(backgroundPreset);
    }

    // 自定义颜色选择
    if (backgroundPreset == 3) { // Custom
        ImGui::ColorEdit3("Color", backgroundColor);
    }

    // 快速预设按钮 - 适合白色主题的选项
    ImGui::Text("Quick Presets:");
    ImGui::SameLine();
    if (ImGui::Button("White")) {
        backgroundColor[0] = 1.0f; backgroundColor[1] = 1.0f; backgroundColor[2] = 1.0f;
        backgroundPreset = 0;
    }
    ImGui::SameLine();
    if (ImGui::Button("Light Gray")) {
        backgroundColor[0] = 0.95f; backgroundColor[1] = 0.95f; backgroundColor[2] = 0.95f;
        backgroundPreset = 1;
    }
    ImGui::SameLine();
    if (ImGui::Button("Light Blue")) {
        backgroundColor[0] = 0.96f; backgroundColor[1] = 0.97f; backgroundColor[2] = 1.0f;
        backgroundPreset = 2;
    }

    ImGui::SliderFloat("View Distance", &viewDistance, 1000.0f, 200000.0f, "%.0f");
    ImGui::SliderFloat("Rotation X", &viewRotationX, -180.0f, 180.0f, "%.1f");
    ImGui::SliderFloat("Rotation Y", &viewRotationY, -180.0f, 180.0f, "%.1f");
}

void Visualizer::applyBackgroundPreset(int preset) {
    switch (preset) {
    case 0: // White
        backgroundColor[0] = 1.0f; backgroundColor[1] = 1.0f; backgroundColor[2] = 1.0f;
        break;
    case 1: // Light Gray
        backgroundColor[0] = 0.95f; backgroundColor[1] = 0.95f; backgroundColor[2] = 0.95f;
        break;
    case 2: // Very Light Blue
        backgroundColor[0] = 0.96f; backgroundColor[1] = 0.97f; backgroundColor[2] = 1.0f;
        break;
    case 3: // Custom - 保持不变
        break;
    }
}