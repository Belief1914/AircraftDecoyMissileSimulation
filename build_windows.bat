@echo off
echo 正在构建飞机-诱饵-导弹仿真系统 V1.0.0...
echo.

if not exist "build" mkdir build
cd build

echo 正在生成构建文件...
cmake -G "Visual Studio 17 2022" -A x64 ..

echo.
echo 正在编译项目...
cmake --build . --config Release

echo.
echo 构建完成！
echo 可执行文件位置: build\bin\Release\AircraftDecoyMissileSimulation.exe
pause