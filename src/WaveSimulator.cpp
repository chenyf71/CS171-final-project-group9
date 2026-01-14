#include "WaveSimulator.h"

#include <algorithm>
#include <cmath>
#include <iostream>

#include "Environment.h"

const float DIV_SQRT2 = 1.0f / std::sqrt(2.0f);

const float FADING_DISTANCE_M    = 3.0f;  // 用于淡入淡出效果的距离，不能为0
const float GEO_SD_DISTANCE_M_TH = 3.0f;  // 用于几何二分的距离倍率阈值
const float GEO_SD_ANGLE_TH      = cos(M_PI / 10);  // 用于几何二分的角度阈值
const float DIS_SD_M_TH          = 1.3f;            // 用于色散二分的倍率阈值
const float DIS_SD_CRITICAL_TH   = 143.0f;          // 用于色散二分的临界阈值
const float DIF_ANGLE_TH =
    cos(M_PI * 82.0f / 180.0f);  // 用于衍射判断的角度阈值（82度）

float wavelength_to_wavenumber(float wavelength) {
  return (2.0f * M_PI) / wavelength;
}
float wavenumber_to_wavelength(float k) {
  return (2.0f * M_PI) / k;
}

glm::vec3 WavePacket::getSpeeds(const float h, const float k) const {
  float t           = tanh(k * h);
  float a           = k * (GRAVITY + WATER_SIGMA_RHO_RATIO * k * k);
  float da          = 3 * k * k * WATER_SIGMA_RHO_RATIO + GRAVITY;
  float ww          = t * a;
  float w           = std::sqrt(ww);  // Eq. 2
  float speed_phase = w / k;          // Eq. 4
  float speed_group =
      (t * da + h * (-t * t + 1) * a) / (2 * w);  // Expansion of Eq. 5
  return {speed_phase, speed_group, w};
}

WaveSimulator::WaveSimulator(size_t maxP) : maxPackets(maxP) {
  glGenBuffers(1, &tboID);
  glGenTextures(1, &tboTexID);
}

WaveSimulator::~WaveSimulator() {
  glDeleteBuffers(1, &tboID);
  glDeleteTextures(1, &tboTexID);
}

glm::vec2 calculateDispersiveSubdivisionAmplitudes(
    float k_old, float k1, float k2, float amplitude_old) {
  float amplitude1 =
      amplitude_old * k2 *
      std::sqrt((WATER_RHO_GRAVITY + WATER_SIGMA * k_old * k_old) /
                (WATER_RHO_GRAVITY * (k1 * k1 + k2 * k2) +
                    2 * WATER_SIGMA * k1 * k1 * k2 * k2));  // Eq. 38
  float amplitude2 = amplitude1 * (k1 / k2);                // Eq. 39
  return {amplitude1, amplitude2};
}

void WaveSimulator::spawnCircularWave(
    glm::vec2 pos, float amplitude, float k, float k_spread) {
  float k_min = k / k_spread;
  float k_max = k * k_spread;
  spawnCircularWave(pos, amplitude, k, k_min, k_max);
}

void WaveSimulator::spawnCircularWave(
    glm::vec2 pos, float amplitude, float k, float k_min, float k_max) {
  float wavelength  = wavenumber_to_wavelength(k);
  float phase_drift = M_PI;  // 初始相位为 π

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

    glm::vec2 p1(pos.x + dirX1 * wavelength, pos.y + dirZ1 * wavelength);
    glm::vec2 p2(pos.x + dirX2 * wavelength, pos.y + dirZ2 * wavelength);
    glm::vec2 dir1 = glm::normalize(glm::vec2(dirX1, dirZ1));
    glm::vec2 dir2 = glm::normalize(glm::vec2(dirX2, dirZ2));

    spawnWavePackage(
        p1, p2, pos, dir1, dir2, amplitude, phase_drift, k, k_min, k_max);
  }
}

void WaveSimulator::spawnDirectionalCircularWave(
    glm::vec2 pos, glm::vec2 velocity, float amplitude, float k_spread) {
  float phase_drift = M_PI;  // 初始相位为 π
  glm::vec2 v_dir   = glm::normalize(velocity);
  float v_mag       = glm::length2(velocity);
  if (v_mag < 0.01f) return;

  // 生成 24 个方向的波包
  const int numDirections = 24;
  for (int i = 0; i < numDirections; i++) {
    float delta_angle = 2.0f * M_PI / numDirections;
    float angle1      = delta_angle * i;
    float angle2      = delta_angle * (i + 1);
    float angle_mid   = delta_angle * (i + 0.5f);
    float dirX1       = cos(angle1);
    float dirZ1       = sin(angle1);
    float dirX2       = cos(angle2);
    float dirZ2       = sin(angle2);
    glm::vec2 dir = glm::normalize(glm::vec2(cos(angle_mid), sin(angle_mid)));
    float dot     = glm::dot(dir, v_dir);
    float dot2    = dot * dot;                 // cos^2(theta)
    float k       = GRAVITY / (v_mag * dot2);  // Eq. 20
    float k_min   = k / k_spread;
    float k_max   = k * k_spread;
    float wavelength = wavenumber_to_wavelength(k);
    glm::vec2 p1(pos.x + dirX1 * wavelength, pos.y + dirZ1 * wavelength);
    glm::vec2 p2(pos.x + dirX2 * wavelength, pos.y + dirZ2 * wavelength);
    glm::vec2 dir1 = glm::normalize(glm::vec2(dirX1, dirZ1));
    glm::vec2 dir2 = glm::normalize(glm::vec2(dirX2, dirZ2));
    spawnWavePackage(
        p1, p2, pos, dir1, dir2, amplitude, phase_drift, k, k_min, k_max);
  }
}

void WaveSimulator::spawnDirectionalRandomWave(
    glm::vec2 pos, glm::vec2 velocity, float amplitude, float k_spread) {
  float phase_drift = M_PI;  // 初始相位为 π
  glm::vec2 v_dir   = glm::normalize(velocity);
  float v_mag       = glm::length2(velocity);
  if (v_mag < 0.01f) return;

  // 生成 1 个随机方向的波包
  float angle_mid  = static_cast<float>(rand()) / RAND_MAX * 2.0f * M_PI;
  float angle1     = angle_mid - (M_PI / 24);  // +/- 7.5度
  float angle2     = angle_mid + (M_PI / 24);
  float dirX1      = cos(angle1);
  float dirZ1      = sin(angle1);
  float dirX2      = cos(angle2);
  float dirZ2      = sin(angle2);
  glm::vec2 dir    = glm::normalize(glm::vec2(cos(angle_mid), sin(angle_mid)));
  float dot        = glm::dot(dir, v_dir);
  float dot2       = dot * dot;                 // cos^2(theta)
  float k          = GRAVITY / (v_mag * dot2);  // Eq. 20
  float k_min      = k / k_spread;
  float k_max      = k * k_spread;
  float wavelength = wavenumber_to_wavelength(k);
  glm::vec2 p1(pos.x + dirX1 * wavelength, pos.y + dirZ1 * wavelength);
  glm::vec2 p2(pos.x + dirX2 * wavelength, pos.y + dirZ2 * wavelength);
  glm::vec2 dir1 = glm::normalize(glm::vec2(dirX1, dirZ1));
  glm::vec2 dir2 = glm::normalize(glm::vec2(dirX2, dirZ2));
  spawnWavePackage(
      p1, p2, pos, dir1, dir2, amplitude, phase_drift, k, k_min, k_max);
}

void WaveSimulator::spawnWavePackage(const glm::vec2 &p1, const glm::vec2 &p2,
    const glm::vec2 &pint, const glm::vec2 &dir1, const glm::vec2 &dir2,
    float amplitude, float phase_drift, float k, float k_min, float k_max) {
  // 在临界 k 处二分
  if ((k_min - DIS_SD_CRITICAL_TH) * (k_max - DIS_SD_CRITICAL_TH) < 0) {
    float k_sub = DIS_SD_CRITICAL_TH;
    float k1    = (k_min + k_sub) / 2;
    float k2    = (k_sub + k_max) / 2;
    glm::vec2 amplitudes =
        calculateDispersiveSubdivisionAmplitudes(k, k1, k2, amplitude);
    spawnWavePackage(p1, p2, pint, dir1, dir2, amplitudes.x, phase_drift, k_sub,
        k_min, k_sub);
    spawnWavePackage(p1, p2, pint, dir1, dir2, amplitudes.y, phase_drift, k_sub,
        k_sub, k_max);
    return;
  }

  if (packets.size() < maxPackets) {
    packets.emplace_back(
        p1, p2, pint, dir1, dir2, amplitude, phase_drift, k, k_min, k_max);
  } else {
    std::cerr
        << "[ERROR] Max wave packets reached! ERROR triggered in function "
           "WaveSimulator::spawnWavePackage"
        << std::endl;
  }
}

float WaveSimulator::getDepthAt(const glm::vec2 &pos) const {
  // Delegate to environment module (bathymetry). Default depth if not
  // configured.
  return ::Environment::getDepthAt(pos);
}

glm::vec2 WaveSimulator::getDepthGradientAt(const glm::vec2 &pos) const {
  // 差分法计算梯度
  const float delta = 0.01f;  // 1 cm
  float depth_x1    = getDepthAt(glm::vec2(pos.x + delta, pos.y));
  float depth_x0    = getDepthAt(glm::vec2(pos.x - delta, pos.y));
  float depth_y1    = getDepthAt(glm::vec2(pos.x, pos.y + delta));
  float depth_y0    = getDepthAt(glm::vec2(pos.x, pos.y - delta));
  float grad_x      = (depth_x1 - depth_x0) / (2 * delta);
  float grad_y      = (depth_y1 - depth_y0) / (2 * delta);
  return glm::vec2(grad_x, grad_y);
}

bool WaveSimulator::shouldReflectionAt(const glm::vec2 &pos_old,
    const glm::vec2 &pos_new, glm::vec2 &pos_i, glm::vec2 &normal) const {
  // TODO
  return ::Environment::segmentIntersectsObstacle(
      pos_old, pos_new, pos_i, normal);
}

glm::vec2 reflectPoint(
    const glm::vec2 &point, const glm::vec2 &pos_i, const glm::vec2 &normal) {
  return point - 2.0f * glm::dot(point - pos_i, normal) * normal;
}

glm::vec2 reflectDirection(const glm::vec2 &dir, const glm::vec2 &normal) {
  return dir - 2.0f * glm::dot(dir, normal) * normal;
}

void WaveSimulator::reflectPacketAt(
    WavePacket &p, const glm::vec2 &pos_i, const glm::vec2 &normal) {
  glm::vec2 p1   = reflectPoint(p.p1, pos_i, normal);
  glm::vec2 p2   = reflectPoint(p.p2, pos_i, normal);
  glm::vec2 pint = reflectPoint(p.pint, pos_i, normal);
  glm::vec2 dir1 = reflectDirection(p.dir1, normal);
  glm::vec2 dir2 = reflectDirection(p.dir2, normal);

  packets.emplace_back(p1, p2, pint, dir1, dir2, p.amplitude, p.phase_drift,
      p.k_main, p.k_min, p.k_max);

  p.type               = REFLECTED_GHOST;
  p.reflected_distance = 0.0f;
}

void WaveSimulator::diffractPacketAt(WavePacket &p, const glm::vec2 &pos_old,
    const glm::vec2 &pos_new, const glm::vec2 &pos_i, const glm::vec2 &normal,
    const glm::vec2 &p_old, const glm::vec2 &p_new) {
  // 衍射处理：波包吸附在物体表面移动
  glm::vec2 dir_in  = glm::normalize(p_new - p_old);
  glm::vec2 tangent = glm::vec2(-normal.y, normal.x);
  if (glm::dot(tangent, dir_in) < 0) tangent = -tangent;

  // 计算旋转 (从 dir_in 到 tangent)
  float c = glm::dot(dir_in, tangent);
  float s = dir_in.x * tangent.y - dir_in.y * tangent.x;

  auto rotate = [&](glm::vec2 v) {
    return glm::vec2(v.x * c - v.y * s, v.x * s + v.y * c);
  };

  p.dir1 = glm::normalize(rotate(p.dir1));
  p.dir2 = glm::normalize(rotate(p.dir2));

  // 修正位置
  float remDist =
      std::max(0.0f, glm::distance(p_old, p_new) - glm::distance(p_old, pos_i));
  glm::vec2 newCenter = pos_i + tangent * remDist + normal * 0.1f;
  glm::vec2 shift     = newCenter - p_new;

  // 更新 pint (相对于波包中心的相对位置进行旋转)
  glm::vec2 relPint = p.pint - p_new;
  p.pint            = newCenter + rotate(relPint);

  p.p1 += shift;
  p.p2 += shift;
}

void WaveSimulator::update(float dt) {
  for (auto &p : packets) {
    glm::vec2 p_old = p.getWavefrontCenter();
    float depth     = getDepthAt(p_old);

    // 计算速度
    glm::vec3 speeds = p.getSpeeds(depth, p.k_main);
    float speedPhase = speeds.x;
    float speedGroup = speeds.y;
    float omega      = speeds.z;

    // 保存当前能量用于振幅衰减计算
    float atn0 = glm::length(p.p1 - p.p2) * p.length;
    float t0   = WATER_RHO_GRAVITY + WATER_SIGMA * p.k_main * p.k_main;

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

    // 4. 振幅衰减
    // 能量守恒衰减
    float atn1 = glm::length(p.p1 - p.p2) * p.length;
    float t1   = WATER_RHO_GRAVITY + WATER_SIGMA * p.k_main * p.k_main;
    p.amplitude *= std::sqrt((atn0 * t0) / (atn1 * t1));  // Eq. 17

    // 5. 波包折射
    glm::vec2 p_new          = p.getWavefrontCenter();
    float depth_new          = getDepthAt(p_new);
    float k_old              = p.k_main;
    const int max_iterations = 10;
    for (int iter = 0; iter < max_iterations; iter++) {
      // 使用新的深度计算当前 k 下的频率
      glm::vec3 speeds_new = p.getSpeeds(depth_new, p.k_main);
      float cp_new         = speeds_new.x;  // phase speed
      float omega_new      = speeds_new.z;
      // 收敛判定
      if (std::abs(omega_new - omega) < 0.001f) break;
      // 使用当前频率和新的深度计算新的 k
      p.k_main = omega / cp_new;
    }
    // 更新 k_min 和 k_max
    float k_scale = p.k_main / k_old;
    p.k_min *= k_scale;
    p.k_max *= k_scale;
    // 更新波包方向
    // Snell 定律折射
    glm::vec2 gradient = getDepthGradientAt(p_new);
    if (glm::dot(gradient, gradient) > 1e-8f) {
      glm::vec2 normal = glm::normalize(gradient);
      float eta        = k_old / p.k_main;

      auto compute_refracted_dir = [&](glm::vec2 dir, glm::vec2 n, float eta) {
        if (glm::dot(n, dir) > 0.0f) n = -n;
        glm::vec2 result = glm::refract(dir, n, eta);
        if (glm::length(result) < 0.001f) return dir;
        return glm::normalize(result);
      };

      p.dir1 = compute_refracted_dir(p.dir1, normal, eta);
      p.dir2 = compute_refracted_dir(p.dir2, normal, eta);

      // 重新计算 pint (射线交点)
      float det = p.dir1.x * p.dir2.y - p.dir1.y * p.dir2.x;
      if (std::abs(det) > 1e-5f) {
        glm::vec2 d = p.p2 - p.p1;
        float t     = (d.x * p.dir2.y - d.y * p.dir2.x) / det;
        p.pint      = p.p1 + p.dir1 * t;
      }
    }

    // 额外的振幅衰减（TODO：要严格复现论文，需要使用 Eq. 18 和 Sec. 3.4 的
    // 算法，但是上述算法只是一种减小计算量的策略，不是真实的物理模拟。这里先暂时忽略）
    p.amplitude *= 0.995f;
    // 振幅非常大，水深非常小时，衰减更快
    p.amplitude *=
        1.0f - std::exp(-depth_new / (p.amplitude + 0.0001f)) * 0.05f;
    // 振幅不应超过水深
    if (p.amplitude * 2 > depth_new) p.amplitude = depth_new / 2.0f;

    // 6. 角度非常大的波包进行反射处理，否则衍射
    glm::vec2 pos_i, normal;
    if (shouldReflectionAt(p_old, p_new, pos_i, normal)) {
      glm::vec2 dir_in = glm::normalize(p_new - p_old);
      float cos_theta  = std::abs(glm::dot(dir_in, normal));
      if (cos_theta < DIF_ANGLE_TH) {
        // 衍射处理
        diffractPacketAt(p, p_old, p_new, pos_i, normal, p_old, p_new);
      } else {
        // 反射处理
        reflectPacketAt(p, pos_i, normal);
      }
    }

    // 7. 处理波包状态转换
    float fadeDist = FADING_DISTANCE_M * p.getWavelength();  // 3λ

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

    if (p.type == REFLECTED_GHOST) {
      p.reflected_distance += glm::length(p_new - p_old);
      if (p.reflected_distance >= fadeDist) {
        p.type = DELETE;
      }
    }

    if (p.amplitude < 0.0001f) {
      p.type = DELETE;
    }
  }

  packets.erase(std::remove_if(packets.begin(), packets.end(),
                    [](const WavePacket &p) {
                      // 如果标记为 DELETE，删除
                      if (p.type == DELETE) return true;

                      // 如果距离原点太远，强制删除
                      if (p.p1.x > 100.0f || p.p1.y > 100.0f ||
                          p.p2.x > 100.0f || p.p2.y > 100.0f ||
                          p.p1.x < -100.0f || p.p1.y < -100.0f ||
                          p.p2.x < -100.0f || p.p2.y < -100.0f)
                        return true;

                      return false;
                    }),
      packets.end());

  // 8. 波包二分

  // Sec. 4.3.1 Geometric Subdivision
  subdivide(
      [](const WavePacket &p) {
        float d = glm::length(p.p1 - p.p2);
        return (d > GEO_SD_DISTANCE_M_TH * p.getWavelength()) ||
               (glm::dot(p.dir1, p.dir2) < GEO_SD_ANGLE_TH);
      },
      [](const WavePacket &pOld, WavePacket &pNew1, WavePacket &pNew2) {
        float r = (glm::length(pOld.p1 - pOld.pint) +
                      glm::length(pOld.p2 - pOld.pint)) /
                  2;
        glm::vec2 dir_sub = pOld.getWavefrontDirection();
        glm::vec2 p_sub   = pOld.pint + dir_sub * r;

        pNew1.p2   = p_sub;
        pNew2.p1   = p_sub;
        pNew1.dir2 = dir_sub;
        pNew2.dir1 = dir_sub;
        pNew1.amplitude *= DIV_SQRT2;
        pNew2.amplitude *= DIV_SQRT2;
      });

  // Sec. 4.3.2 Dispersive Subdivision
  subdivide(
      [](const WavePacket &p) {
        return p.length > DIS_SD_M_TH * p.original_length;
      },
      [](const WavePacket &pOld, WavePacket &pNew1, WavePacket &pNew2) {
        float k_sub  = (pOld.k_min + pOld.k_max) / 2.0f;
        pNew1.k_max  = k_sub;
        pNew2.k_min  = k_sub;
        pNew1.k_main = (pNew1.k_min + pNew1.k_max) / 2;
        pNew2.k_main = (pNew2.k_min + pNew2.k_max) / 2;

        float length          = (pOld.length - pOld.original_length) / 2.0f;
        pNew1.length          = length;
        pNew2.length          = length;
        pNew1.original_length = 3 * pNew1.getWavelength();
        pNew2.original_length = 3 * pNew2.getWavelength();

        glm::vec2 amplitudes = calculateDispersiveSubdivisionAmplitudes(
            pOld.k_main, pNew1.k_main, pNew2.k_main, pOld.amplitude);
        pNew1.amplitude = amplitudes.x;
        pNew2.amplitude = amplitudes.y;
      });
}

void WaveSimulator::subdivide(std::function<bool(const WavePacket &)> condition,
    std::function<void(const WavePacket &, WavePacket &, WavePacket &)>
        splitLogic) {
  std::vector<size_t> indices_to_split;

  // 1. Find packets to split
  for (size_t i = 0; i < packets.size(); i++) {
    const WavePacket &p = packets[i];
    if (p.type != NORMAL) continue;
    if (condition(p)) {
      indices_to_split.push_back(i);
    }
  }

  // 2. Perform split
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

    splitLogic(pOld, pNew1, pNew2);

    packets.push_back(pNew1);
    packets.push_back(pNew2);
  }
}

void WaveSimulator::uploadUniforms(Shader &shader) {
  shader.setInt("uPacketCount", static_cast<int>(packets.size()));

  // Serialize data to std::vector<float>
  packetData.clear();
  packetData.reserve(
      packets.size() * 8);  // 2 vec4s per packet * 4 floats = 8 floats

  for (const auto &p : packets) {
    // Pixel 0: pint.xy, dir.xy
    packetData.push_back(p.pint.x);
    packetData.push_back(p.pint.y);

    glm::vec2 D = p.getWavefrontDirection();
    packetData.push_back(D.x);
    packetData.push_back(D.y);

    // Pixel 1: amplitude, k, phase_drift, dist_travel_min
    packetData.push_back(p.amplitude * p.weight);
    packetData.push_back(p.k_main);
    packetData.push_back(p.phase_drift);

    float dist_travel_max = glm::length(p.getWavefrontCenter() - p.pint);
    float wavelength      = p.getWavelength();
    float dist_travel_min = dist_travel_max - 3.0f * wavelength;
    packetData.push_back(dist_travel_min);
  }

  if (!packetData.empty()) {
    // 1. Bind Buffer and upload data
    glBindBuffer(GL_TEXTURE_BUFFER, tboID);
    glBufferData(GL_TEXTURE_BUFFER, packetData.size() * sizeof(float),
        packetData.data(), GL_DYNAMIC_DRAW);

    // 2. Bind Texture to Buffer
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_BUFFER, tboTexID);
    glTexBuffer(GL_TEXTURE_BUFFER, GL_RGBA32F, tboID);

    // 3. Set sampler uniform to unit 2
    shader.setInt("uWavePackets", 2);
  }
}

float WaveSimulator::getWaveHeightAt(const glm::vec2 &pos) const {
  float h = 0.0f;

  for (const auto &p : packets) {
    // 1. 粗略的距离剔除 (优化性能)
    // 只要波包中心到位置的距离不是特别远
    float distSq = glm::length2(pos - p.pint);
    if (distSq > 10000.0f) continue;
    if (p.amplitude < 0.0001f) continue;

    // 2. 计算几何参数 (与 Shader 逻辑对齐)
    float wavelength = p.getWavelength();
    // 计算波包目前的传播距离范围
    float dist_travel_max = glm::length(p.getWavefrontCenter() - p.pint);
    float dist_travel_min =
        dist_travel_max - 3.0f * wavelength;  // 假设波包长 3λ

    float dist_travel = glm::length(pos - p.pint);

    // 计算 U (纵向归一化坐标)
    float u =
        (dist_travel - dist_travel_min) / (dist_travel_max - dist_travel_min);
    if (u < 0.0f || u > 1.0f) continue;

    // 计算 V (横向归一化坐标)
    // 使用波包的主方向
    glm::vec2 dir  = glm::normalize(p.getWavefrontDirection());
    glm::vec2 diff = pos - p.pint;
    // 二维叉乘计算切向距离
    float dist_tangential = diff.x * dir.y - diff.y * dir.x;

    // 假设波包宽度大约是 3λ 到 6λ，这里为了匹配视觉取一个近似值
    float width = 3.0f * wavelength;
    float v     = (dist_tangential + width) / (2.0f * width);

    if (v < 0.0f || v > 1.0f) continue;

    // 3. 计算波形
    // 余弦包络 (Cosine Window)
    float phi =
        ((1.0f - cos(2.0f * M_PI * u)) * (1.0f - cos(2.0f * M_PI * v))) * 0.25f;

    // 波相位
    float phase = p.k_main * (dist_travel - p.phase_drift);

    h += p.amplitude * p.weight * phi * cos(phase);
  }
  return h;
}