#include "WaveSimulator.h"

#include <algorithm>
#include <cmath>
#include <iostream>

#define DIV_SQRT2 1 / 1.41421356237f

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
      packet.p1          = glm::vec2(x, z);
      packet.p2          = glm::vec2(x, z);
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
  // TODO: 更新波包 pint，与反射、折射等相关

  for (auto &p : packets) {
    // 1. 粒子(能量包)随群速度移动 (Eq. 13)
    p.p1 += p.dir1 * p.speed_group * dt;
    p.p2 += p.dir2 * p.speed_group * dt;

    // 2. 更新相位 (Eq. 15)
    float phase_delta = dt * (p.speed_phase - p.speed_group);
    p.phase_drift += phase_delta;

    // 3. 简单的振幅衰减 (Viscosity)
    p.amplitude *= 0.99995f;

    // 4. 处理波包状态转换
    float fadeDist = 3.0f * p.wavelength;

    if (p.type == FADINGIN) {
      p.weight += phase_delta / fadeDist;  // 3λ 内淡入
      if (p.weight >= 1.0f) {
        p.weight = 1.0f;
        p.type   = NORMAL;
      }
    } else if (p.type == FADINGOUT) {
      p.weight -= phase_delta / fadeDist;  // 3λ 内淡出
      if (p.weight <= 0.0f) {
        p.weight = 0.0f;
        p.type   = DELETE;
      }
    }

    if (p.amplitude < 0.01f) {
      p.type = DELETE;
    }
  }

  packets.erase(std::remove_if(packets.begin(), packets.end(),
                    [](const WavePacket &p) { return p.type == DELETE; }),
      packets.end());

  // TODO：移除完全离开模拟区域的波包

  // 波包二分
  std::vector<size_t> indices_to_split;  // 记录需要二分的波包索引

  // Sec. 4.3.1 Geometric Subdivision
  // 第一次遍历，找出需要二分的波包
  for (size_t i = 0; i < packets.size(); i++) {
    WavePacket &p = packets[i];
    float d       = glm::length(p.p1 - p.p2);
    if (p.type != NORMAL) continue;  // 只处理普通波包
    if (d > 3 * p.wavelength) {
      indices_to_split.push_back(i);
      continue;
    }
    if (glm::dot(p.dir1, p.dir2) < cos(M_PI / 10)) {  // 18度
      indices_to_split.push_back(i);
      continue;
    }
  }

  // 第二次遍历，执行二分
  for (auto it = indices_to_split.rbegin(); it != indices_to_split.rend();
      ++it) {
    size_t idx       = *it;
    WavePacket &pOld = packets[idx];
    WavePacket pNew1 = pOld;
    WavePacket pNew2 = pOld;

    pOld.type    = FADINGOUT;
    pNew1.type   = FADINGIN;
    pNew2.type   = FADINGIN;
    pNew1.weight = 0.0f;
    pNew2.weight = 0.0f;

    float r = glm::length(
        pOld.p1 - pOld.pint);  // NOTE: 这里假设了 p1 和 p2 距离 pint 相等
    glm::vec2 dir_sub = glm::normalize(pOld.dir1 + pOld.dir2);
    glm::vec2 p_sub   = pOld.pint + dir_sub * r;

    pNew1.p2   = p_sub;
    pNew2.p1   = p_sub;
    pNew1.dir2 = dir_sub;
    pNew2.dir1 = dir_sub;
    pNew1.amplitude *= DIV_SQRT2;
    pNew2.amplitude *= DIV_SQRT2;
    packets.push_back(pNew1);
    packets.push_back(pNew2);
  }

  // TODO: Sec. 4.3.2 Dispersive Subdivision
}

void WaveSimulator::uploadUniforms(Shader &shader) {
  shader.setInt("uPacketCount", (int)packets.size());

  // Serialize data to std::vector<float>
  packetData.clear();
  packetData.reserve(
      packets.size() * 12);  // 3 vec4s per packet * 4 floats = 12 floats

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
    packetData.push_back(p.amplitude * p.weight);
    packetData.push_back(p.wavelength);
    packetData.push_back(p.k_main);
    packetData.push_back(p.phase_drift);
  }

  if (!packetData.empty()) {
    // 1. Bind Buffer and upload data
    glBindBuffer(GL_TEXTURE_BUFFER, tboID);
    glBufferData(GL_TEXTURE_BUFFER, packetData.size() * sizeof(float),
        packetData.data(), GL_DYNAMIC_DRAW);

    // 2. Bind Texture to Buffer
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_BUFFER, tboTexID);
    glTexBuffer(GL_TEXTURE_BUFFER, GL_RGBA32F, tboID);

    // 3. Set sampler uniform to unit 0
    shader.setInt("uWavePackets", 0);
  }
}
