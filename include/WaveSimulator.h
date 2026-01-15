#pragma once
#include <cmath>
#include <functional>
#include <glm/glm.hpp>
#include <glm/gtx/norm.hpp>
#include <vector>

#include "Shader.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

const float GRAVITY               = 9.81f;    // 重力加速度
const float WATER_RHO             = 1000.0f;  // 水的密度 kg/m^3
const float WATER_SIGMA           = 0.0728f;  // 水的表面张力 N/m
const float WATER_SIGMA_RHO_RATIO = WATER_SIGMA / WATER_RHO;
const float WATER_RHO_GRAVITY     = GRAVITY * WATER_RHO;

enum WavePacketType {
  NORMAL          = 0,
  FADINGIN        = 1,
  FADINGOUT       = 2,
  DELETE          = 3,
  REFLECTED_GHOST = 4,
};

// 论文核心数据结构
class WavePacket {
public:
  WavePacket(const glm::vec2 &p1_, const glm::vec2 &p2_, const glm::vec2 &pint_,
      const glm::vec2 &dir1_, const glm::vec2 &dir2_, float amplitude_,
      float phase_drift_, float k_main_, float k_min_, float k_max_,
      WavePacketType type_ = NORMAL, float weight_ = 1.0f)
      : p1(p1_),
        p2(p2_),
        pint(pint_),
        dir1(dir1_),
        dir2(dir2_),
        amplitude(amplitude_),
        phase_drift(phase_drift_),
        k_main(k_main_),
        k_min(k_min_),
        k_max(k_max_),
        type(type_),
        weight(weight_) {
    float wavelength_ = (2 * M_PI) / k_main;
    length            = 3 * wavelength_;
    original_length   = length;
  }

  // 允许使用编译器生成的拷贝/移动构造和赋值
  WavePacket(const WavePacket &)            = default;
  WavePacket(WavePacket &&)                 = default;
  WavePacket &operator=(const WavePacket &) = default;
  WavePacket &operator=(WavePacket &&)      = default;

  glm::vec2 p1;
  glm::vec2 p2;
  glm::vec2 pint;     // 圆心位置
  glm::vec2 dir1;     // must be normalized
  glm::vec2 dir2;     // must be normalized
  float amplitude;    // 振幅
  float phase_drift;  // 累积相位
  float k_main;
  float k_min;
  float k_max;
  float length;
  float original_length;
  WavePacketType type      = NORMAL;
  float weight             = 1.0f;  // 用于计算叠加时的权重
  float reflected_distance = 0.0f;  // 反射距离累计（用于淡入淡出计算）

  float getWavelength() const { return (2.0f * M_PI) / k_main; }
  glm::vec3 getSpeeds(const float h, const float k) const;
  glm::vec2 getWavefrontCenter() const { return 0.5f * (p1 + p2); }
  glm::vec2 getWavefrontDirection() const {
    return glm::normalize(dir1 + dir2);
  }
};

class WaveSimulator {
public:
  WaveSimulator(size_t maxPackets = 65536);
  ~WaveSimulator();

  // 获取当前位置水深
  float getDepthAt(const glm::vec2 &pos) const;

  // 获取当前位置水深的梯度
  glm::vec2 getDepthGradientAt(const glm::vec2 &pos) const;

  // 获取当前波包是否需要反射
  bool shouldReflectionAt(const glm::vec2 &pos_old, const glm::vec2 &pos_new,
      glm::vec2 &pos_i, glm::vec2 &normal) const;

  // 处理反射逻辑
  void reflectPacketAt(
      WavePacket &packet, const glm::vec2 &pos_i, const glm::vec2 &normal);

  // 处理衍射逻辑
  void diffractPacketAt(WavePacket &p, const glm::vec2 &pos_old,
      const glm::vec2 &pos_new, const glm::vec2 &pos_i, const glm::vec2 &normal,
      const glm::vec2 &p_old, const glm::vec2 &p_new);

  // 生成一个波包
  void spawnWavePackage(const glm::vec2 &p1, const glm::vec2 &p2,
      const glm::vec2 &pint, const glm::vec2 &dir1, const glm::vec2 &dir2,
      float amplitude, float phase_drift, float k, float k_min, float k_max);

  // 生成一个圆形波浪（非物理准确）
  void spawnCircularWave(
      glm::vec2 pos, float amplitude, float k, float k_spread);
  void spawnCircularWave(
      glm::vec2 pos, float amplitude, float k, float k_min, float k_max);

  // 生成一个物体划过水面导致带初始速度的圆形波浪
  void spawnDirectionalCircularWave(glm::vec2 pos, glm::vec2 velocity,
      float amplitude, float k_spread = 1.5f);

  void spawnDirectionalRandomWave(glm::vec2 pos, glm::vec2 velocity,
      float amplitude, float k_spread = 1.5f);

  // 每帧物理更新
  void update(float dt);

  // 将数据传给 GPU
  void uploadUniforms(Shader &shader);

  // 获取当前粒子数量
  int getPacketCount() const { return packets.size(); }

  // 获取所有波包（用于 Debug）
  const std::vector<WavePacket> &getPackets() const { return packets; }

  // 获取指定位置的波浪叠加高度 (用于船只浮力)
  float getWaveHeightAt(const glm::vec2 &pos) const;

private:
  std::vector<WavePacket> packets;
  size_t maxPackets;

  // OpenGL Texture Buffer Object handles
  unsigned int tboID;
  unsigned int tboTexID;
  std::vector<float> packetData;

  void subdivide(std::function<bool(const WavePacket &)> condition,
      std::function<void(const WavePacket &, WavePacket &, WavePacket &)>
          splitLogic);
};