#include <glad/glad.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>

#include "Camera.h"
#include "DebugVisualizer.h"
#include "Shader.h"
#include "Skybox.h"
#include "Texture.h"
#include "WaterMesh.h"
#include "WaveSimulator.h"

// ==========================================
// 全局变量
// ==========================================
const unsigned int SCR_WIDTH  = 1920;
const unsigned int SCR_HEIGHT = 1080;

Camera *camera  = nullptr;
float lastX     = SCR_WIDTH / 2.0f;
float lastY     = SCR_HEIGHT / 2.0f;
bool firstMouse = true;

// 时间系统
float deltaTime = 0.0f;
float lastFrame = 0.0f;

// 交互状态
bool spacePressed  = false;
bool isPaused      = false;
bool xPressed      = false;
bool stepRequested = false;

// ==========================================
// 回调函数声明
// ==========================================
void framebuffer_size_callback(GLFWwindow *window, int width, int height);
void mouse_callback(GLFWwindow *window, double xpos, double ypos);
void scroll_callback(GLFWwindow *window, double xoffset, double yoffset);
void processInput(
    GLFWwindow *window, WaveSimulator &sim, DebugVisualizer &debugVis);

// ==========================================
// 主函数
// ==========================================
int main() {
  glfwInit();
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

  GLFWwindow *window = glfwCreateWindow(
      SCR_WIDTH, SCR_HEIGHT, "Final Project: Water Wave Packets", NULL, NULL);
  if (window == NULL) {
    std::cout << "Failed to create GLFW window" << std::endl;
    glfwTerminate();
    return -1;
  }
  glfwMakeContextCurrent(window);

  camera = new Camera(glm::vec3(0.0f, 5.0f, 40.0f), glm::vec3(0.0f, 1.0f, 0.0f),
      -90.0f, -35.0f);

  glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
  glfwSetCursorPosCallback(window, mouse_callback);
  glfwSetScrollCallback(window, scroll_callback);
  glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

  // 2. 加载 GLAD
  if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
    std::cout << "Failed to initialize GLAD" << std::endl;
    return -1;
  }

  glEnable(GL_DEPTH_TEST);
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

  // 3. 资源初始化
  Shader waterShader("shaders/water_vs.glsl", "shaders/water_fs.glsl");
  WaterMesh waterMesh(500, 0.2f);

  // 物理引擎
  WaveSimulator waveSim(65536);

  // 初始化调试器
  DebugVisualizer debugVis;
  debugVis.init();

  // 纹理资源
  Texture waterNormalMap("resources/textures/water_normal.jpg");
  std::vector<std::string> faces{"resources/skybox2/px.png",
      "resources/skybox2/nx.png", "resources/skybox2/py.png",
      "resources/skybox2/ny.png", "resources/skybox2/pz.png",
      "resources/skybox2/nz.png"};
  Skybox skybox(faces);

  // Shader 配置
  waterShader.use();
  waterShader.setInt("skybox", 0);
  waterShader.setInt("normalMap", 1);
  // uWavePackets (TBO) 默认为 2

  // 4. 渲染循环
  while (!glfwWindowShouldClose(window)) {
    float currentFrame = static_cast<float>(glfwGetTime());
    deltaTime          = currentFrame - lastFrame;
    lastFrame          = currentFrame;

    // 输入处理
    processInput(window, waveSim, debugVis);

    // 物理更新 (带暂停/单步功能)
    float simDeltaTime = 0.0f;
    if (!isPaused) {
      simDeltaTime = (deltaTime > 0.05f) ? 0.05f : deltaTime;
    } else if (stepRequested) {
      simDeltaTime  = 0.1f;  // 单步时长
      stepRequested = false;
    }

    if (simDeltaTime > 0.0f) {
      waveSim.update(simDeltaTime);
    }

    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glm::mat4 projection = glm::perspective(glm::radians(camera->Zoom),
        (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 1000.0f);
    glm::mat4 view       = camera->GetViewMatrix();

    // 画天空盒
    glDepthMask(GL_FALSE);
    skybox.draw(view, projection);
    glDepthMask(GL_TRUE);

    // 画水面
    waterShader.use();
    waterShader.setMat4("projection", projection);
    waterShader.setMat4("view", view);
    waterShader.setMat4("model", glm::mat4(1.0f));
    waterShader.setVec3("viewPos", camera->Position);
    waterShader.setFloat("time", currentFrame);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, skybox.getTextureID());
    glActiveTexture(GL_TEXTURE1);
    waterNormalMap.bind(1);

    // 上传数据 (绑定 GL_TEXTURE2)
    waveSim.uploadUniforms(waterShader);
    waterMesh.draw();

    debugVis.draw(waveSim, projection, view, glm::mat4(1.0f));

    glfwSwapBuffers(window);
    glfwPollEvents();
  }

  delete camera;
  glfwTerminate();
  return 0;
}

void processInput(
    GLFWwindow *window, WaveSimulator &sim, DebugVisualizer &debugVis) {
  if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
    glfwSetWindowShouldClose(window, true);

  if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
    camera->ProcessKeyboard(FORWARD, deltaTime);
  if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
    camera->ProcessKeyboard(BACKWARD, deltaTime);
  if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
    camera->ProcessKeyboard(LEFT, deltaTime);
  if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
    camera->ProcessKeyboard(RIGHT, deltaTime);
  if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS)
    camera->ProcessKeyboard(UP, deltaTime);
  if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
    camera->ProcessKeyboard(DOWN, deltaTime);

  static bool wasSpacePressed = false;
  static glm::vec2 lastSpawnPos(0.0f);

  if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) {
    float spawnDist = 15.0f;
    glm::vec2 spawnPos(camera->Position.x + camera->Front.x * spawnDist,
        camera->Position.z + camera->Front.z * spawnDist);

    if (wasSpacePressed) {
      glm::vec2 velocity = (spawnPos - lastSpawnPos) / deltaTime;
      sim.spawnDirectionalCircularWave(spawnPos, velocity,
          std::min(0.03f / glm::length2(velocity), 0.02f), 1.05f);
    }

    lastSpawnPos    = spawnPos;
    wasSpacePressed = true;
  } else {
    wasSpacePressed = false;
  }

  if (glfwGetKey(window, GLFW_KEY_X) == GLFW_PRESS && !xPressed) {
    if (!isPaused)
      isPaused = true;
    else
      stepRequested = true;
    xPressed = true;
  }
  if (glfwGetKey(window, GLFW_KEY_X) == GLFW_RELEASE) xPressed = false;

  if (glfwGetKey(window, GLFW_KEY_C) == GLFW_PRESS) {
    isPaused      = false;
    stepRequested = false;
  }

  debugVis.processInput(window);
}

void framebuffer_size_callback(GLFWwindow *window, int width, int height) {
  glViewport(0, 0, width, height);
}

void mouse_callback(GLFWwindow *window, double xposIn, double yposIn) {
  if (!camera) return;
  float xpos = static_cast<float>(xposIn);
  float ypos = static_cast<float>(yposIn);
  if (firstMouse) {
    lastX      = xpos;
    lastY      = ypos;
    firstMouse = false;
  }
  camera->ProcessMouseMovement(xpos - lastX, lastY - ypos);
  lastX = xpos;
  lastY = ypos;
}

void scroll_callback(GLFWwindow *window, double xoffset, double yoffset) {
  if (!camera) return;
  camera->ProcessMouseScroll(static_cast<float>(yoffset));
}
