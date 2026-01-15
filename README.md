# CS171 Project - Water Simulation

Group 9
Author: 陈艺飞、叶浩徐、钱嘉烨

## Description

This project implements a real-time water simulation using wave packets based on the paper *[Water Wave Packets](https://dl.acm.org/doi/10.1145/3072959.3073678)*.

## Features

- **Real-time Water Simulation**: Implements water wave packets for realistic and efficient water surface simulation.
- **Dynamic Wave Interaction**:
  - Spawn circular waves with mouse clicks.
  - Generate directional waves based on camera movement.
- **Environment Interaction**:
  - Includes a buoyancy-simulated boat moving along a path.
  - Stationary obstacles (Rocks) and shoreline interaction (Beach).
- **Rendering**:
  - Realistic water rendering with normal mapping and reflection.
  - Skybox environment.
- **Debug Tools**: Visualizer for wave packets and simulation data.

## Dependencies

The project relies on the following libraries (included in `lib/`):

- [GLFW](https://www.glfw.org/): For window creation and input handling.
- [GLM](https://github.com/g-truc/glm): Mathematics library for graphics software.
- [GLAD](https://glad.dav1d.de/): OpenGL Multi-Language Loader.

## Build Instructions

Ensure you have **CMake** and a C++ compiler installed.

1. **Create a build directory**:

   ```bash
   mkdir build
   cd build
   ```

2. **Configure the project**:

   ```bash
   cmake ..
   ```

3. **Build the project**:

   - On Linux/macOS:

     ```bash
     make
     ```

   - On Windows (Visual Studio):
     Open the generated `.sln` file and build the solution, or run:

     ```bash
     cmake --build . --config Release
     ```

4. **Run the executable**:

   ```bash
   ./WaterWavePackets
   ```

   *(Note: On Windows, it may be `.\Release\WaterWavePackets.exe` or `.\WaterWavePackets.exe` depending on the generator)*

## Controls

| Key / Action   | Description                                                          |
| :------------- | :------------------------------------------------------------------- |
| **W, A, S, D** | Move Camera (Forward, Left, Backward, Right)                         |
| **Q, E**       | Move Camera (Down, Up)                                               |
| **Mouse**      | Look around (FPS style)                                              |
| **Scroll**     | XML Zoom (Field of View)                                             |
| **Left Click** | Spawn a circular wave at the center of the screen                    |
| **Space**      | Spawn directional random waves (hold while moving)                   |
| **X**          | Pause simulation (First press) / Step one frame (Subsequent presses) |
| **C**          | Resume simulation                                                    |
| **Z**          | Toggle Debug Visualization                                           |
