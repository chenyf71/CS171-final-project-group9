#include "WaveSimulator.h"

#include <algorithm>
#include <cmath>
#include <iostream>

WaveSimulator::WaveSimulator(int maxP) : maxPackets(maxP) {
    glGenBuffers(1, &tboID);
    glGenTextures(1, &tboTexID);
}


void WaveSimulator::spawnCircularWave(
    float x, float z, float amplitude, float wavelength) {
  // 生成 12 个方向的波包
  const int numDirections = 12;
  for (int i = 0; i < numDirections; i++) {
    float delta_angle = 2.0f * M_PI / numDirections;
    float angle1      = delta_angle * i;
    float angle2      = delta_angle * (i + 1);
    float dirX1       = cos(angle1);
    float dirZ1       = sin(angle1);
    float dirX2       = cos(angle2);
    float dirZ2       = sin(angle2);

    if (packets.size() < maxPackets) {
      WavePacket packet;
      // TODO: 从 0 完成初始化
      packet.p1          = glm::vec2(x + 3 * dirX1, z + 3 * dirZ1);
      packet.p2          = glm::vec2(x + 3 * dirX2, z + 3 * dirZ2);
      packet.pint        = glm::vec2(x, z);
      packet.dir1        = glm::normalize(glm::vec2(dirX1, dirZ1));
      packet.dir2        = glm::normalize(glm::vec2(dirX2, dirZ2));
      packet.amplitude   = amplitude;
      packet.wavelength  = wavelength;
      packet.phase_drift = 0.0f;

      // 计算波数 k 和速度
      packet.k_main = 2.0f * M_PI / wavelength;

      // TODO: 当前为深水波假设，如果考虑浅水需要修改这里
      packet.speed_phase = std::sqrt(GRAVITY / packet.k_main);
      packet.speed_group = 0.5f * packet.speed_phase;

      packets.push_back(packet);
    } else {
      std::cerr
          << "[ERROR] Max wave packets reached! ERROR triggered in function "
             "WaveSimulator::spawnCircularWave"
          << std::endl;
      break;
    }
  }
}

void WaveSimulator::update(float dt) {
  for (auto &p : packets) {
    // 1. 粒子(能量包)随群速度移动
    p.p1 += p.dir1 * p.speed_group * dt;
    p.p2 += p.dir2 * p.speed_group * dt;

    // 2. 更新相位
    p.phase_drift += dt * (p.speed_phase - p.speed_group);

    // 3. 简单的振幅衰减 (Viscosity)
    p.amplitude *= 0.9995f;
  }

  // 移除太弱的波包
  packets.erase(std::remove_if(packets.begin(), packets.end(),
                    [](const WavePacket &p) { return p.amplitude < 0.01f; }),
      packets.end());
}

void WaveSimulator::uploadUniforms(Shader &shader) {
  shader.setInt("uPacketCount", (int)packets.size());

  // Serialize data to std::vector<float>
  packetData.clear();
  packetData.reserve(packets.size() * 12); // 3 vec4s per packet * 4 floats = 12 floats

  for (const auto &p : packets) {
    // Pixel 0: p1.xy, p2.xy
    packetData.push_back(p.p1.x);
    packetData.push_back(p.p1.y);
    packetData.push_back(p.p2.x);
    packetData.push_back(p.p2.y);

    // Pixel 1: dir.xy, pint.xy
    glm::vec2 D = p.dir1 + p.dir2;
    packetData.push_back(D.x);
    packetData.push_back(D.y);
    packetData.push_back(p.pint.x);
    packetData.push_back(p.pint.y);

    // Pixel 2: amplitude, wavelength, k, phase_drift
    packetData.push_back(p.amplitude);
    packetData.push_back(p.wavelength);
    packetData.push_back(p.k_main);
    packetData.push_back(p.phase_drift);
  }

  if (!packetData.empty()) {
    // 1. Bind Buffer and upload data
    glBindBuffer(GL_TEXTURE_BUFFER, tboID);
    glBufferData(GL_TEXTURE_BUFFER, packetData.size() * sizeof(float), packetData.data(),
                 GL_DYNAMIC_DRAW);

    // 2. Bind Texture to Buffer
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_BUFFER, tboTexID);
    glTexBuffer(GL_TEXTURE_BUFFER, GL_RGBA32F, tboID);

    // 3. Set sampler uniform to unit 0
    shader.setInt("uWavePackets", 0);
  }
}

