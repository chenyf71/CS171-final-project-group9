#pragma once
#include <glm/glm.hpp>
#include <vector>

#include "Shader.h"

enum WavePacketType { NORMAL = 0, FADINGIN = 1, FADINGOUT = 2, DELETE = 3 };

// 论文核心数据结构
struct WavePacket {
  glm::vec2 p1;
  glm::vec2 p2;
  glm::vec2 pint;     // 圆心位置
  glm::vec2 dir1;     // must be normalized
  glm::vec2 dir2;     // must be normalized
  float amplitude;    // 振幅
  float wavelength;   // 波长
  float phase_drift;  // 累积相位
  float speed_group;  // 群速度 Cg
  float speed_phase;  // 相速度 Cp
  // float k_min;
  float k_main;
  // float k_max;
  WavePacketType type = NORMAL;
  float weight        = 1.0f;  // 用于计算叠加时的权重
};

class WaveSimulator {
public:
  WaveSimulator(int maxPackets = 100);

  // 生成一个波包
  void spawnCircularWave(
      float x, float z, float amplitude = 0.1f, float wavelength = 0.5f);

  // 每帧物理更新
  void update(float dt);

  // 将数据传给 GPU
  void uploadUniforms(Shader &shader);

  // 获取当前粒子数量
  int getPacketCount() const { return packets.size(); }

private:
  std::vector<WavePacket> packets;
  int maxPackets;
  const float GRAVITY = 9.81f;

  // OpenGL Texture Buffer Object handles
  unsigned int tboID;
  unsigned int tboTexID;
  std::vector<float> packetData;
};