#pragma once
#include "Shader.h"
#include <glm/glm.hpp>
#include <vector>

// 论文核心数据结构
struct WavePacket {
  glm::vec2 pos;       // 粒子位置
  glm::vec2 dir;       // 传播方向
  float amplitude;     // 振幅
  float wavelength;    // 波长
  float phase;         // 累积相位
  float envelope_size; // 包络大小 (sigma)

  float speed_group; // 群速度 Cg
  float speed_phase; // 相速度 Cp
  float wavenumber;  // k
};

class WaveSimulator {
public:
  WaveSimulator(int maxPackets = 100);

  // 生成一个波包
  void spawnPacket(float x, float z, float dirX, float dirZ);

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
};