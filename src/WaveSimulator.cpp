#include "WaveSimulator.h"
#include <algorithm>
#include <cmath>
#include <iostream>

WaveSimulator::WaveSimulator(int maxP) : maxPackets(maxP) {}

void WaveSimulator::spawnPacket(float x, float z, float dirX, float dirZ) {
  if (packets.size() >= maxPackets)
    return;

  WavePacket p;
  p.pos = glm::vec2(x, z);
  p.dir = glm::normalize(glm::vec2(dirX, dirZ));

  // 初始参数 - 可根据艺术效果调整
  p.amplitude = 0.5f;
  p.wavelength = 4.0f + (rand() % 200) / 100.0f; // 随机波长 [4.0, 6.0]
  p.envelope_size = p.wavelength * 2.5f;
  p.phase = 0.0f;

  // --- 物理计算 (Paper Section 3.1) ---
  const float PI = 3.1415926f;
  p.wavenumber = 2.0f * PI / p.wavelength; // k

  // Deep water assumption (Simplification)
  // Dispersion relation: omega^2 = g * k
  float omega = sqrt(GRAVITY * p.wavenumber);

  // Formula (3): Cp = omega / k
  p.speed_phase = omega / p.wavenumber;

  // Formula (5): Cg = d(omega)/dk
  // For deep water gravity waves: Cg = 0.5 * Cp
  p.speed_group = 0.5f * p.speed_phase;

  packets.push_back(p);
  // std::cout << "Spawned packet. Count: " << packets.size() << std::endl;
}

void WaveSimulator::update(float dt) {
  for (auto &p : packets) {
    // 1. 粒子(能量包)随群速度移动
    p.pos += p.dir * p.speed_group * dt;

    // 2. 更新相位: 波纹相对于包络移动的速度是 (Cp - Cg)
    float relative_speed = p.speed_phase - p.speed_group;
    p.phase += relative_speed * p.wavenumber * dt;

    // 3. 简单的振幅衰减 (Viscosity)
    p.amplitude *= 0.9995f;
  }

  // 移除太弱的波包
  packets.erase(
      std::remove_if(packets.begin(), packets.end(),
                     [](const WavePacket &p) { return p.amplitude < 0.01f; }),
      packets.end());
}

void WaveSimulator::uploadUniforms(Shader &shader) {
  shader.setInt("uPacketCount", (int)packets.size());

  // 注意：这里使用简单的 Uniform Array，生产环境建议用 UBO
  for (int i = 0; i < packets.size(); i++) {
    std::string base = "uPackets[" + std::to_string(i) + "]";
    shader.setVec2(base + ".pos", packets[i].pos);
    shader.setVec2(base + ".dir", packets[i].dir);
    shader.setFloat(base + ".amplitude", packets[i].amplitude);
    shader.setFloat(base + ".wavelength", packets[i].wavelength);
    shader.setFloat(base + ".phase", packets[i].phase);
    shader.setFloat(base + ".envelope_size", packets[i].envelope_size);
  }
}