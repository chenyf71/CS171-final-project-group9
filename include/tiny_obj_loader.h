// tinyobjloader single-header (minimal, trimmed) - simplified for this project
// Full project: https://github.com/tinyobjloader/tinyobjloader
// This is a reduced, permissive version suitable for basic OBJ loading
// (positions, normals, texcoords, indices).

#ifndef TINY_OBJ_LOADER_SINGLE_HEADER
#define TINY_OBJ_LOADER_SINGLE_HEADER

#include <fstream>
#include <glm/glm.hpp>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

namespace tinyobj {
struct attrib_t {
  std::vector<float> vertices;   // x,y,z
  std::vector<float> normals;    // x,y,z
  std::vector<float> texcoords;  // u,v
};

struct shape_t {
  std::vector<unsigned int> indices;  // flat indices (v/t/n triplets packed as
                                      // sequential unsigned ints)
};

inline bool LoadObj(attrib_t &attrib, std::vector<shape_t> &shapes,
    const std::string &filename) {
  std::ifstream in(filename);
  if (!in) return false;

  attrib.vertices.clear();
  attrib.normals.clear();
  attrib.texcoords.clear();
  shapes.clear();
  shapes.emplace_back();

  std::vector<glm::vec3> temp_v;
  std::vector<glm::vec3> temp_n;
  std::vector<glm::vec2> temp_t;

  std::string line;
  while (std::getline(in, line)) {
    if (line.size() < 2) continue;
    std::istringstream ss(line);
    std::string prefix;
    ss >> prefix;
    if (prefix == "v") {
      float x, y, z;
      ss >> x >> y >> z;
      temp_v.emplace_back(x, y, z);
    } else if (prefix == "vn") {
      float x, y, z;
      ss >> x >> y >> z;
      temp_n.emplace_back(x, y, z);
    } else if (prefix == "vt") {
      float u, v;
      ss >> u >> v;
      temp_t.emplace_back(u, v);
    } else if (prefix == "f") {
      // support triangulated faces and quad (split into triangles)
      std::vector<std::string> elems;
      std::string token;
      while (ss >> token) elems.push_back(token);
      auto parse = [&](const std::string &s, int &vi, int &ti, int &ni) {
        vi = ti = ni = -1;
        size_t p1    = s.find('/');
        if (p1 == std::string::npos) {
          vi = std::stoi(s) - 1;
          return;
        }
        size_t p2 = s.find('/', p1 + 1);
        vi        = (p1 > 0) ? (std::stoi(s.substr(0, p1)) - 1) : -1;
        if (p2 == std::string::npos) {
          ti = std::stoi(s.substr(p1 + 1)) - 1;
          return;
        }
        if (p2 == p1 + 1) {
          // v//n
          ni = std::stoi(s.substr(p2 + 1)) - 1;
        } else {
          ti = std::stoi(s.substr(p1 + 1, p2 - p1 - 1)) - 1;
          ni = std::stoi(s.substr(p2 + 1)) - 1;
        }
      };
      // triangulate polygon fan
      for (size_t i = 1; i + 1 < elems.size(); ++i) {
        int vi[3], ti[3], ni[3];
        parse(elems[0], vi[0], ti[0], ni[0]);
        parse(elems[i], vi[1], ti[1], ni[1]);
        parse(elems[i + 1], vi[2], ti[2], ni[2]);
        for (int k = 0; k < 3; ++k) {
          int idx_v = vi[k];
          if (idx_v >= 0 && idx_v < (int)temp_v.size()) {
            attrib.vertices.push_back(temp_v[idx_v].x);
            attrib.vertices.push_back(temp_v[idx_v].y);
            attrib.vertices.push_back(temp_v[idx_v].z);
          } else {
            attrib.vertices.push_back(0);
            attrib.vertices.push_back(0);
            attrib.vertices.push_back(0);
          }
          if (ti[k] >= 0 && ti[k] < (int)temp_t.size()) {
            attrib.texcoords.push_back(temp_t[ti[k]].x);
            attrib.texcoords.push_back(temp_t[ti[k]].y);
          } else {
            attrib.texcoords.push_back(0);
            attrib.texcoords.push_back(0);
          }
          if (ni[k] >= 0 && ni[k] < (int)temp_n.size()) {
            attrib.normals.push_back(temp_n[ni[k]].x);
            attrib.normals.push_back(temp_n[ni[k]].y);
            attrib.normals.push_back(temp_n[ni[k]].z);
          } else {
            // placeholder normal
            attrib.normals.push_back(0);
            attrib.normals.push_back(1);
            attrib.normals.push_back(0);
          }
          shapes[0].indices.push_back((unsigned int)(shapes[0].indices.size()));
        }
      }
    }
  }
  return true;
}

}  // namespace tinyobj

#endif
