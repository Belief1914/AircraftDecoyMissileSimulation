飞机-导弹-诱饵三方对抗仿真软件 (ADMS)
Aircraft-Decoy-Missile Simulation System
版本: V1.0.0

【软件基本信息】
软件名称：飞机-导弹-诱饵三方对抗仿真软件
英文名称：Aircraft-Decoy-Missile Simulation System (ADMS)
版本号：V1.0.0
开发语言：C++
开发工具：Visual Studio 2022, CMake
开发日期：2025
版权所有：© 2025 白强、陈赛楠 、张恒

【软件简介】
本软件是一个基于C++和OpenGL的三方对抗仿真系统，专门用于模拟飞机、诱饵和导弹之间的动态对抗过程。软件采用质心干扰原理和精确的物理模型，通过三维可视化界面实时展示对抗过程，为电磁对抗研究、航空航天教学和军事仿真提供可靠的仿真平台。

【软件获取与部署】
本软件以源代码形式发布，用户需要自行编译生成可执行文件。


获取方式：
1. 下载 AircraftDecoyMissileSimulation_V1.0.0_SourceCode.zip 压缩包
2. 解压到任意目录
3. 按照编译说明进行编译

【主要功能特性】
1. 三方对抗仿真
     飞机机动飞行仿真
     导弹追踪与导引仿真  
     诱饵释放与干扰效果仿真

2. 参数化配置
     飞机初始位置、速度参数设置
     导弹杀伤半径、触发半径参数设置
     诱饵释放角度、速度、寿命参数设置
     环境参数（空气密度等）设置

3. 三维可视化
     实时3D轨迹显示
     多视角观察支持
     轨迹颜色区分显示
     爆炸效果可视化

4. 仿真控制
     连续自动仿真模式
     单步仿真模式
     实时暂停与继续
     仿真重置功能

【技术特点】
1. 物理模型精确
     基于牛顿力学体系的运动方程
     质心干扰原理数学建模
     空气动力学效应模拟

2. 数值计算稳定
     四阶龙格-库塔(RK4)积分方法
     数值稳定性保护机制
     实时物理状态更新

3. 架构设计合理
     模块化代码结构
     清晰的类层次设计
     可扩展的接口设计

【系统要求】
操作系统：Windows 10/11 (64位)
处理器：1.8 GHz 或更快的64位处理器（推荐多核处理器）
内存：4GB RAM（推荐16GB）
显卡：支持OpenGL 2.0及以上
存储空间：2GB 可用空间（仅运行），50GB可用空间（用于安装Visual Studio 2022及编译环境）

【快速开始】
1. 下载发布包并解压
2. 运行 build_windows.bat（Windows） 
3. 运行 build/bin/Release/AircraftDecoyMissileSimulation.exe

 【依赖说明】
本项目已包含所有必要的第三方库，无需单独安装：
  FreeGLUT : 版本 3.8.0(已包含在 external/freeglut/)
  Dear ImGui  : 版本 1.92.5 (已包含在 external/Imgui/)

用户无需手动下载或安装这些依赖，CMake会自动配置。

【编译环境要求】
  CMake 3.15 或更高版本
  Visual Studio 2022（包含"使用C++的桌面开发"工作负载）
  Windows SDK
  确保系统环境变量配置正确

【编译运行说明】
1. 环境准备
    安装CMake 3.15或更高版本
    安装Visual Studio 2022（包含C++开发工具）

2. 编译步骤
   Windows系统（推荐）：
     双击运行 build_windows.bat 脚本自动编译
     或手动执行：
        mkdir build
        cd build
        cmake ..
        cmake --build . --config Release

   通用方法：
     mkdir build && cd build
     cmake ..
     cmake --build . --config Release

3. 运行程序
   编译完成后，在 build/bin/Release/ 目录下找到：
     AircraftDecoyMissileSimulation.exe
   双击该文件即可运行程序

【文件结构说明】
AircraftDecoyMissileSimulation_V1.0.0/
├── src/                    # 源代码目录
│   ├── main.cpp           # 程序入口，GLUT初始化
│   ├── SimulationSystem.cpp # 仿真核心逻辑
│   ├── Visualizer.cpp     # 可视化渲染
│   └── version.cpp        # 版本信息
├── include/               # 头文件目录
│   ├── SimulationParameters.h # 仿真参数定义
│   ├── SimulationSystem.h    # 仿真系统接口
│   ├── Vector3.h          # 三维向量数学库
│   ├── Visualizer.h       # 可视化接口
│   └── version.h          # 版本信息头文件
├── external/              # 第三方库
│   ├── imgui/            # 图形用户界面库
│   └── freeglut/         # OpenGL工具库
├── CMakeLists.txt         # 项目构建配置
├── build_windows.bat      # Windows编译脚本
├── build.sh              # 通用编译脚本
└── README.md            # 本说明文件

【核心算法说明】
1. 运动学计算
     飞机三阶段机动变轨算法
     导弹主动段/被动段追踪算法
     诱饵释放动力学计算

2. 数值积分
     RK4四阶龙格-库塔方法
     数值稳定性保护
     实时状态更新

3. 碰撞检测
     三维空间距离计算
     杀伤半径判定
     触发半径判定

【软件应用领域】
1. 军事仿真研究 - 电磁对抗效果评估
2. 航空航天教育 - 飞行器动力学教学
3. 战术验证平台 - 干扰策略效果分析
4. 科研实验工具 - 空战场景模拟

【技术支持】
如在编译或使用过程中遇到问题，请联系开发团队获取技术支持。

【版本历史】
V1.0.0 
  初始发布版本
  完成核心仿真功能
  实现三维可视化界面
  提供完整的参数配置

【版权声明】
本软件受版权法保护，未经开发者书面许可，任何单位和个人不得对软件进行复制、修改、反编译或用于商业用途。

【备注】
本软件以源代码形式发布，用户需要具备基本的编译环境搭建能力。
本软件仅供学习和研究使用。

============================================
飞机-导弹-诱饵三方对抗仿真软件 (ADMS)
版本 V1.0.0
源代码发布版本
版权所有 © 2025
============================================