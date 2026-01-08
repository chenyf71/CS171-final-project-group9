#include <glad/glad.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>

#include "Camera.h"
#include "Shader.h"
#include "WaterMesh.h"
#include "WaveSimulator.h"
#include "DebugVisualizer.h"

// ==========================================
// 全局变量
// ==========================================
const unsigned int SCR_WIDTH  = 1280;
const unsigned int SCR_HEIGHT = 720;

bool isSimulationRunning = false;

// 相机系统
Camera camera(glm::vec3(0.0f, 10.0f, 30.0f));  // 初始位置 (0, 10, 30)
float lastX     = SCR_WIDTH / 2.0f;
float lastY     = SCR_HEIGHT / 2.0f;
bool firstMouse = true;

// 时间系统
float deltaTime = 0.0f;
float lastFrame = 0.0f;

// 交互状态
bool spacePressed = false;

// ==========================================
// 回调函数声明
// ==========================================
void framebuffer_size_callback(GLFWwindow *window, int width, int height);
void mouse_callback(GLFWwindow *window, double xpos, double ypos);
void scroll_callback(GLFWwindow *window, double xoffset, double yoffset);
void processInput(GLFWwindow *window, WaveSimulator &sim, DebugVisualizer &debugVis);

// ==========================================
// 主函数
// ==========================================
int main() {
  // 1. 初始化 GLFW
  glfwInit();
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

  // 创建窗口
  GLFWwindow *window = glfwCreateWindow(
      SCR_WIDTH, SCR_HEIGHT, "Final Project: Water Wave Packets", NULL, NULL);
  if (window == NULL) {
    std::cout << "Failed to create GLFW window" << std::endl;
    glfwTerminate();
    return -1;
  }
  glfwMakeContextCurrent(window);

  // 注册回调函数
  glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
  glfwSetCursorPosCallback(window, mouse_callback);
  glfwSetScrollCallback(window, scroll_callback);

  // 隐藏光标并捕捉它 (FPS 风格)
  glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

  // 2. 加载 GLAD
  if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
    std::cout << "Failed to initialize GLAD" << std::endl;
    return -1;
  }

  glEnable(GL_DEPTH_TEST);

  // 3. 初始化模块
  Shader waterShader("shaders/water_vs.glsl", "shaders/water_fs.glsl");
  WaterMesh waterMesh(200, 0.1f);  // 200x200 网格
  WaveSimulator waveSim(65536);    // 最大 65536 个波包

  DebugVisualizer debugVis;
  debugVis.init();

  // 初始生成几个波浪
  waveSim.spawnCircularWave(0, 0, 0.1, 1);
  // waveSim.spawnCircularWave(-5, 5, 1, 0);

  float FPS = 60.0f;
  float frameTime = 1.0f / FPS;

  // 4. 渲染循环
  while (!glfwWindowShouldClose(window)) {
    // 时间计算
    float currentFrame = static_cast<float>(glfwGetTime());
    deltaTime          = currentFrame - lastFrame;
    lastFrame          = currentFrame;

    // 输入处理
    processInput(window, waveSim, debugVis);

    // 物理更新
    waveSim.update(deltaTime);

    // 渲染设置
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // 激活 Shader
    waterShader.use();

    // --- 相机矩阵变换 ---
    // Projection Matrix (投影矩阵): 处理 FOV 和 屏幕比例
    glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom),
        (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 1000.0f);
    waterShader.setMat4("projection", projection);

    // View Matrix (观察矩阵): 处理相机位置和方向
    glm::mat4 view = camera.GetViewMatrix();
    waterShader.setMat4("view", view);

    // Model Matrix (模型矩阵): 物体本身的位置
    glm::mat4 model = glm::mat4(1.0f);
    waterShader.setMat4("model", model);

    // 上传粒子数据 & 绘制
    waveSim.uploadUniforms(waterShader);
    waterMesh.draw();

    debugVis.draw(waveSim, projection, view, glm::mat4(1.0f));

    // 交换缓冲
    glfwSwapBuffers(window);
    glfwPollEvents();

    // 控制帧率
    float frameEndTime = static_cast<float>(glfwGetTime());
    float elapsedTime  = frameEndTime - currentFrame;
    if (elapsedTime < frameTime) {
      glfwWaitEventsTimeout(frameTime - elapsedTime);
    }
  }

  glfwTerminate();
  return 0;
}

// ==========================================
// 函数实现
// ==========================================

void processInput(GLFWwindow *window, WaveSimulator &sim, DebugVisualizer &debugVis) {
  if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
    glfwSetWindowShouldClose(window, true);

  // --- 相机移动 (WASD + Q/E) ---
  if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
    camera.ProcessKeyboard(FORWARD, deltaTime);
  if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
    camera.ProcessKeyboard(BACKWARD, deltaTime);
  if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
    camera.ProcessKeyboard(LEFT, deltaTime);
  if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
    camera.ProcessKeyboard(RIGHT, deltaTime);
  // 可选：Q下降，E上升
  if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS)
    camera.ProcessKeyboard(UP, deltaTime);
  if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
    camera.ProcessKeyboard(DOWN, deltaTime);

  // --- 波浪生成 ---
  if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS && !spacePressed) {
    // 简单地在相机正下方附近的随机位置生成
    float spawnX = camera.Position.x + (rand() % 20 - 10);
    float spawnZ = camera.Position.z + (rand() % 20 - 10) - 10.0f;

    sim.spawnCircularWave(spawnX, spawnZ);
    spacePressed = true;
  }
  if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_RELEASE) {
    spacePressed = false;
  }

  debugVis.processInput(window);
}

void framebuffer_size_callback(GLFWwindow *window, int width, int height) {
  glViewport(0, 0, width, height);
}

void mouse_callback(GLFWwindow *window, double xposIn, double yposIn) {
  float xpos = static_cast<float>(xposIn);
  float ypos = static_cast<float>(yposIn);

  if (firstMouse) {
    lastX      = xpos;
    lastY      = ypos;
    firstMouse = false;
  }

  float xoffset = xpos - lastX;
  float yoffset =
      lastY - ypos;  // 注意这里是相反的，因为y坐标从底部往上是增大的
  lastX = xpos;
  lastY = ypos;

  camera.ProcessMouseMovement(xoffset, yoffset);
}

void scroll_callback(GLFWwindow *window, double xoffset, double yoffset) {
  camera.ProcessMouseScroll(static_cast<float>(yoffset));
}