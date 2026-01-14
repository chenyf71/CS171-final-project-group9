#include <glad/glad.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <cmath>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>

#include "Camera.h"
#include "DebugVisualizer.h"
#include "Environment.h"
#include "Model.h"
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
void mouse_button_callback(
    GLFWwindow *window, int button, int action, int mods);
// helper: convert screen pos -> world ray (origin, direction)
void screenPosToWorldRay(float mouseX, float mouseY, int screenWidth,
    int screenHeight, const glm::mat4 &view, const glm::mat4 &proj,
    glm::vec3 &out_origin, glm::vec3 &out_dir);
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
  // 让鼠标按键回调能访问 waveSim
  glfwSetWindowUserPointer(window, &waveSim);
  glfwSetMouseButtonCallback(window, mouse_button_callback);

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

  // boat shader (used for model or cube fallback)
  Shader boatShader("shaders/debug_vs.glsl", "shaders/debug_fs.glsl");
  // Try load boat model (complete scheme). If load fails, fallback to cube
  // below.
  Model boatModel;
  bool boatModelLoaded = boatModel.loadFromFile("resources/models/boat.obj");

  // Boat simulation state
  glm::vec3 boatPos(0.0f, 0.0f, 0.0f);
  glm::vec3 boatPrevPos = boatPos;
  glm::vec3 boatVelocity(0.0f);
  float boatSpeed      = 3.0f;  // units per second
  float boatPathRadius = 12.0f;

  // spawning control: distance-based to avoid frame-rate dependent spawns
  glm::vec2 lastSpawnPosBoat(boatPos.x, boatPos.z);
  float spawnInterval = 0.6f;  // world units between successive spawns

  // Fallback: if model not loaded, create simple cube VAO
  unsigned int boatVAO = 0, boatVBO = 0, boatEBO = 0;
  if (!boatModelLoaded) {
    // cube vertices (position xyz, color rgb)
    float verts[] = {
        // positions         // colors
        -0.5f, 0.0f, -0.5f, 0.8f, 0.2f, 0.1f,  // 0
        0.5f, 0.0f, -0.5f, 0.8f, 0.2f, 0.1f,   // 1
        0.5f, 0.0f, 0.5f, 0.8f, 0.2f, 0.1f,    // 2
        -0.5f, 0.0f, 0.5f, 0.8f, 0.2f, 0.1f,   // 3
        -0.5f, 1.0f, -0.5f, 0.8f, 0.2f, 0.1f,  // 4
        0.5f, 1.0f, -0.5f, 0.8f, 0.2f, 0.1f,   // 5
        0.5f, 1.0f, 0.5f, 0.8f, 0.2f, 0.1f,    // 6
        -0.5f, 1.0f, 0.5f, 0.8f, 0.2f, 0.1f    // 7
    };
    unsigned int inds[] = {
        0, 1, 2, 2, 3, 0,  // bottom
        4, 5, 6, 6, 7, 4,  // top
        0, 1, 5, 5, 4, 0,  // front
        1, 2, 6, 6, 5, 1,  // right
        2, 3, 7, 7, 6, 2,  // back
        3, 0, 4, 4, 7, 3   // left
    };
    glGenVertexArrays(1, &boatVAO);
    glGenBuffers(1, &boatVBO);
    glGenBuffers(1, &boatEBO);
    glBindVertexArray(boatVAO);
    glBindBuffer(GL_ARRAY_BUFFER, boatVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, boatEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(inds), inds, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(
        0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void *)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float),
        (void *)(3 * sizeof(float)));
    glBindVertexArray(0);
  }

  // Create a cube VAO for rock rendering (unit cube centered at origin)
  unsigned int rockVAO = 0, rockVBO = 0, rockEBO = 0;
  {
    float cubeVerts[] = {
        // positions         // colors (brown)
        -0.5f,
        -0.5f,
        -0.5f,
        0.45f,
        0.36f,
        0.30f,
        0.5f,
        -0.5f,
        -0.5f,
        0.45f,
        0.36f,
        0.30f,
        0.5f,
        0.5f,
        -0.5f,
        0.45f,
        0.36f,
        0.30f,
        -0.5f,
        0.5f,
        -0.5f,
        0.45f,
        0.36f,
        0.30f,
        -0.5f,
        -0.5f,
        0.5f,
        0.45f,
        0.36f,
        0.30f,
        0.5f,
        -0.5f,
        0.5f,
        0.45f,
        0.36f,
        0.30f,
        0.5f,
        0.5f,
        0.5f,
        0.45f,
        0.36f,
        0.30f,
        -0.5f,
        0.5f,
        0.5f,
        0.45f,
        0.36f,
        0.30f,
    };
    unsigned int cubeInds[] = {0, 1, 2, 2, 3, 0, 4, 5, 6, 6, 7, 4, 0, 1, 5, 5,
        4, 0, 1, 2, 6, 6, 5, 1, 2, 3, 7, 7, 6, 2, 3, 0, 4, 4, 7, 3};
    glGenVertexArrays(1, &rockVAO);
    glGenBuffers(1, &rockVBO);
    glGenBuffers(1, &rockEBO);
    glBindVertexArray(rockVAO);
    glBindBuffer(GL_ARRAY_BUFFER, rockVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(cubeVerts), cubeVerts, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, rockEBO);
    glBufferData(
        GL_ELEMENT_ARRAY_BUFFER, sizeof(cubeInds), cubeInds, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(
        0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void *)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float),
        (void *)(3 * sizeof(float)));
    glBindVertexArray(0);
  }

  // Try load rock model from resources (fallback to cube if not found)
  Model rockModel;
  bool rockModelLoaded =
      rockModel.loadFromFile("resources/models/rock/rock.obj");

  // Create a quad VAO for shallow region visualization (XZ plane, unit quad)
  unsigned int shallowVAO = 0, shallowVBO = 0, shallowEBO = 0;
  {
    float quadVerts[] = {
        // x,z positions (we'll use y=0 in model matrix), colors (sand)
        0.0f,
        0.0f,
        0.0f,
        0.94f,
        0.86f,
        0.67f,
        1.0f,
        0.0f,
        0.0f,
        0.94f,
        0.86f,
        0.67f,
        1.0f,
        0.0f,
        1.0f,
        0.94f,
        0.86f,
        0.67f,
        0.0f,
        0.0f,
        1.0f,
        0.94f,
        0.86f,
        0.67f,
    };
    unsigned int quadInds[] = {0, 1, 2, 2, 3, 0};
    glGenVertexArrays(1, &shallowVAO);
    glGenBuffers(1, &shallowVBO);
    glGenBuffers(1, &shallowEBO);
    glBindVertexArray(shallowVAO);
    glBindBuffer(GL_ARRAY_BUFFER, shallowVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quadVerts), quadVerts, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, shallowEBO);
    glBufferData(
        GL_ELEMENT_ARRAY_BUFFER, sizeof(quadInds), quadInds, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(
        0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void *)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float),
        (void *)(3 * sizeof(float)));
    glBindVertexArray(0);
  }

  // 初始化：把船放到路径起始位置并设置为水面高度
  {
    float t0         = 0.0f;
    boatPos.x        = boatPathRadius * cos(t0 * 0.2f);
    boatPos.z        = boatPathRadius * sin(t0 * 0.2f);
    float h0         = waveSim.getDepthAt(glm::vec2(boatPos.x, boatPos.z));
    boatPos.y        = h0;
    boatPrevPos      = boatPos;
    lastSpawnPosBoat = glm::vec2(boatPos.x, boatPos.z);
    if (boatModelLoaded) boatModel.position = boatPos;
  }

  // 注册环境：添加一块浅水滩和一块大石头障碍
  {
    // shallow region (beach) near +x side
    Environment::ShallowRegion beach;
    beach.min   = glm::vec2(8.0f, -6.0f);
    beach.max   = glm::vec2(16.0f, 6.0f);
    beach.depth = 0.5f;  // shallow (half meter)
    Environment::addShallowRegion(beach);

    // big rock obstacle (circle)
    Environment::Obstacle rock;
    rock.center = glm::vec2(-5.0f, 2.0f);
    rock.radius = 3.5f;
    Environment::addObstacle(rock);
  }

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

    // draw shallow region (beach) overlay slightly above water to avoid
    // z-fighting
    boatShader.use();
    boatShader.setMat4("projection", projection);
    boatShader.setMat4("view", view);
    // For each shallow region in Environment, draw quad
    {
      // We know we added one beach at min=(8,-6), max=(16,6)
      glm::vec2 minP(8.0f, -6.0f);
      glm::vec2 maxP(16.0f, 6.0f);
      float width = maxP.x - minP.x;
      float depth = maxP.y - minP.y;
      glm::mat4 modelShallow =
          glm::translate(glm::mat4(1.0f), glm::vec3(minP.x, 0.01f, minP.y));
      modelShallow = glm::scale(modelShallow, glm::vec3(width, 1.0f, depth));
      boatShader.setMat4("model", modelShallow);
      glBindVertexArray(shallowVAO);
      glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
      glBindVertexArray(0);
    }

    // draw rock obstacle (prefer loaded model)
    {
      glm::vec2 center(-5.0f, 2.0f);
      float radius        = 3.5f;
      glm::mat4 modelRock = glm::translate(
          glm::mat4(1.0f), glm::vec3(center.x, radius * 0.5f, center.y));
      modelRock = glm::scale(modelRock, glm::vec3(radius * 2.0f));
      if (rockModelLoaded) {
        rockModel.draw(boatShader, modelRock);
      } else {
        boatShader.setMat4("model", modelRock);
        glBindVertexArray(rockVAO);
        glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);
      }
    }

    // draw boat: update position along a simple circular path and spawn waves
    {
      // move boat along circular path in xz plane
      float t     = currentFrame;
      boatPrevPos = boatPos;
      boatPos.x   = boatPathRadius * cos(t * 0.2f);
      boatPos.z   = boatPathRadius * sin(t * 0.2f);

      // compute velocity in xz
      boatVelocity =
          (boatPos - boatPrevPos) / (deltaTime > 0.0f ? deltaTime : 1.0f);

      // spawn directional waves based on travel distance (frame-rate
      // independent)
      float velLen2 =
          boatVelocity.x * boatVelocity.x + boatVelocity.z * boatVelocity.z;
      glm::vec2 curXZ(boatPos.x, boatPos.z);
      float distSinceLast = glm::length(curXZ - lastSpawnPosBoat);
      if (velLen2 > 0.001f && distSinceLast >= spawnInterval) {
        glm::vec2 vel2(boatVelocity.x, boatVelocity.z);
        float speed    = glm::length(vel2);
        float amp      = 0.01f + 0.02f * glm::clamp(speed / 6.0f, 0.0f,
                                             1.0f);  // scale amplitude with speed
        float k_spread = 1.5f;
        waveSim.spawnDirectionalCircularWave(curXZ, vel2, amp, k_spread);

        // advance lastSpawnPosBoat forward by spawnInterval steps to avoid
        // multiple spawns for large jumps
        glm::vec2 dir = glm::normalize(curXZ - lastSpawnPosBoat);
        if (!std::isnan(dir.x) && !std::isnan(dir.y)) {
          while (glm::length(curXZ - lastSpawnPosBoat) >= spawnInterval) {
            lastSpawnPosBoat += dir * spawnInterval;
          }
        } else {
          lastSpawnPosBoat = curXZ;
        }
      }

      // get water height at boat position and set model y
      float h = waveSim.getDepthAt(glm::vec2(boatPos.x, boatPos.z));

      glm::mat4 modelBoat =
          glm::translate(glm::mat4(1.0f), glm::vec3(boatPos.x, h, boatPos.z));

      boatShader.use();
      boatShader.setMat4("projection", projection);
      boatShader.setMat4("view", view);
      boatShader.setMat4("model", modelBoat);

      if (boatModelLoaded) {
        boatModel.position = glm::vec3(boatPos.x, h, boatPos.z);
        // scale and orient the model so it's visible in the scene
        glm::mat4 modelScaled =
            modelBoat * glm::scale(glm::mat4(1.0f), glm::vec3(2.5f));
        boatModel.draw(boatShader, modelScaled);
      } else {
        glBindVertexArray(boatVAO);
        glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);
      }
    }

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

void screenPosToWorldRay(float mouseX, float mouseY, int screenWidth,
    int screenHeight, const glm::mat4 &view, const glm::mat4 &proj,
    glm::vec3 &out_origin, glm::vec3 &out_dir) {
  // Normalized Device Coordinates
  float x = (2.0f * mouseX) / screenWidth - 1.0f;
  float y = 1.0f - (2.0f * mouseY) / screenHeight;
  glm::vec4 rayNDC(x, y, -1.0f, 1.0f);
  glm::mat4 inv = glm::inverse(proj * view);

  // point on near plane in world space
  glm::vec4 nearPoint = inv * glm::vec4(rayNDC.x, rayNDC.y, -1.0f, 1.0f);
  nearPoint /= nearPoint.w;
  // point on far plane in world space
  glm::vec4 farPoint = inv * glm::vec4(rayNDC.x, rayNDC.y, 1.0f, 1.0f);
  farPoint /= farPoint.w;

  out_origin = glm::vec3(nearPoint);
  out_dir    = glm::normalize(glm::vec3(farPoint - nearPoint));
}

void mouse_button_callback(
    GLFWwindow *window, int button, int action, int mods) {
  if (button != GLFW_MOUSE_BUTTON_LEFT || action != GLFW_PRESS) return;
  if (!camera) return;

  // retrieve simulator pointer
  void *ptr = glfwGetWindowUserPointer(window);
  if (!ptr) return;
  WaveSimulator *sim = static_cast<WaveSimulator *>(ptr);

  // get cursor and framebuffer size
  double mx, my;
  int width, height;
  glfwGetCursorPos(window, &mx, &my);
  glfwGetFramebufferSize(window, &width, &height);

  // build matrices
  glm::mat4 projection = glm::perspective(
      glm::radians(camera->Zoom), (float)width / (float)height, 0.1f, 1000.0f);
  glm::mat4 view = camera->GetViewMatrix();

  glm::vec3 origin, dir;
  screenPosToWorldRay(static_cast<float>(mx), static_cast<float>(my), width,
      height, view, projection, origin, dir);

  // intersect with water plane y = 0
  const float planeY = 0.0f;
  if (fabs(dir.y) < 1e-6f) return;
  float t = (planeY - origin.y) / dir.y;
  if (t <= 0.0f) return;
  glm::vec3 hit = origin + t * dir;

  // spawn a circular wave at hit.x, hit.z
  glm::vec2 spawnPos(hit.x, hit.z);
  float amplitude = 0.02f;
  float k         = 1.5f;
  float k_spread  = 1.5f;
  sim->spawnCircularWave(spawnPos, amplitude, k, k_spread);
}
