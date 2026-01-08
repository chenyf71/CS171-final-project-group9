#include "WaveSimulator.h"

#include <algorithm>
#include <cmath>
#include <iostream>

#define DIV_SQRT2 1 / 1.41421356237f

const float FADING_DISTANCE_M = 3.0f;  // 用于淡入淡出效果的距离，不能为0！！！
const float GEO_SD_DISTANCE_M_TH = 3.0f;       // 用于几何二分的阈值
const float GEO_SD_ANGLE_TH = cos(M_PI / 10);  // 用于几何二分的阈值（18度）
const float DIS_SD_M_TH     = 1.3f;            // 用于色散二分的阈值

glm::vec2 WavePacket::getSpeeds(const float h, const float k) const {
  float t           = tanh(k * h);
  float a           = k * (GRAVITY + WATER_SIGMA_RHO_RATIO * k * k);
  float da          = 3 * k * k * WATER_SIGMA_RHO_RATIO + GRAVITY;
  float ww          = t * a;
  float w           = std::sqrt(ww);  // Eq. 2
  float speed_phase = w / k;          // Eq. 4
  float speed_group =
      (t * da + h * (-t * t + 1) * a) / (2 * w);  // Expansion of Eq. 5
  return {speed_phase, speed_group};
}

WaveSimulator::WaveSimulator(int maxP) : maxPackets(maxP) {
  glGenBuffers(1, &tboID);
  glGenTextures(1, &tboTexID);
}

void WaveSimulator::spawnCircularWave(
    float x, float z, float amplitude, float wavelength) {
  // TODO: 在临界 k 处二分

  // 生成 24 个方向的波包
  const int numDirections = 24;
  for (int i = 0; i < numDirections; i++) {
    float delta_angle = 2.0f * M_PI / numDirections;
    float angle1      = delta_angle * i;
    float angle2      = delta_angle * (i + 1);
    float dirX1       = cos(angle1);
    float dirZ1       = sin(angle1);
    float dirX2       = cos(angle2);
    float dirZ2       = sin(angle2);

    if (packets.size() < maxPackets) {
      glm::vec2 p1(x, z);
      glm::vec2 p2(x, z);
      glm::vec2 pint(x, z);
      glm::vec2 dir1    = glm::normalize(glm::vec2(dirX1, dirZ1));
      glm::vec2 dir2    = glm::normalize(glm::vec2(dirX2, dirZ2));
      float phase_drift = 0.0f;

      // 计算波数 k 和速度
      float k     = 2.0f * M_PI / wavelength;
      float k_min = k / 1.5f;
      float k_max = k * 1.5f;

      packets.emplace_back(p1, p2, pint, dir1, dir2, amplitude, wavelength,
          phase_drift, k, k_min, k_max);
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

  const float depth = 1.0;  // TODO: 水深设为常数

  for (auto &p : packets) {
    // 计算速度
    glm::vec2 speeds = p.getSpeeds(depth, p.k_main);
    float speedPhase = speeds.x;
    float speedGroup = speeds.y;

    // 1. 粒子(能量包)随群速度移动 (Eq. 13)
    p.p1 += p.dir1 * speedGroup * dt;
    p.p2 += p.dir2 * speedGroup * dt;

    // 2. 更新相位 (Eq. 15)
    float phase_delta = dt * (speedPhase - speedGroup);
    p.phase_drift += phase_delta;

    // 3. 更新波包长度（色散） (Eq. 14)
    float speedGroupFast = p.getSpeeds(depth, p.k_max).y;
    float speedGroupSlow = p.getSpeeds(depth, p.k_min).y;
    p.length += std::abs(speedGroupFast - speedGroupSlow) * dt;

    // 4. 简单的振幅衰减 (Viscosity)
    p.amplitude *= 0.99995f;

    // 5. 处理波包状态转换
    float fadeDist = FADING_DISTANCE_M * p.wavelength;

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

    if (p.amplitude < 0.0001f) {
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
    if (d > GEO_SD_DISTANCE_M_TH * p.wavelength) {
      indices_to_split.push_back(i);
      continue;
    }
    if (glm::dot(p.dir1, p.dir2) < GEO_SD_ANGLE_TH) {  // 18度
      indices_to_split.push_back(i);
      continue;
    }
  }

  // 第二次遍历，执行二分
  for (auto it = indices_to_split.rbegin(); it != indices_to_split.rend();
      ++it) {
    size_t idx = *it;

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

  // Sec. 4.3.2 Dispersive Subdivision
  indices_to_split.clear();

  // 第一次遍历，找出需要二分的波包
  for (size_t i = 0; i < packets.size(); i++) {
    WavePacket &p = packets[i];
    if (p.type != NORMAL) continue;  // 只处理普通波包
    if (p.length > DIS_SD_M_TH * p.original_length) {
      indices_to_split.push_back(i);
    }
  }

  // 第二次遍历，执行二分
  for (auto it = indices_to_split.rbegin(); it != indices_to_split.rend();
      ++it) {
    size_t idx = *it;

    WavePacket &pOld = packets[idx];
    WavePacket pNew1 = pOld;
    WavePacket pNew2 = pOld;

    pOld.type    = FADINGOUT;
    pNew1.type   = FADINGIN;
    pNew2.type   = FADINGIN;
    pNew1.weight = 0.0f;
    pNew2.weight = 0.0f;

    float k_sub  = (pOld.k_min + pOld.k_max) / 2.0f;
    pNew1.k_max  = k_sub;
    pNew2.k_min  = k_sub;
    pNew1.k_main = (pNew1.k_min + pNew1.k_max) / 2;
    pNew2.k_main = (pNew2.k_min + pNew2.k_max) / 2;

    float length          = (pOld.length - pOld.original_length) / 2.0f;
    pNew1.length          = length;
    pNew2.length          = length;
    pNew1.wavelength      = 2.0f * M_PI / pNew1.k_main;
    pNew2.wavelength      = 2.0f * M_PI / pNew2.k_main;

    pNew1.amplitude *=
        pNew2.k_main *
        std::sqrt(
            (WATER_RHO_GRAVITY + WATER_SIGMA * pOld.k_main * pOld.k_main) /
            (WATER_RHO_GRAVITY * (pNew1.k_main * pNew1.k_main +
                                     pNew2.k_main * pNew2.k_main) +
                2 * WATER_SIGMA * pNew1.k_main * pNew1.k_main * pNew2.k_main *
                    pNew2.k_main));  // Eq. 38
    pNew2.amplitude =
        pNew1.amplitude * (pNew1.k_main / pNew2.k_main);  // Eq. 39

    packets.push_back(pNew1);
    packets.push_back(pNew2);
  }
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
