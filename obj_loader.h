#ifndef OBJ_LOADER_H
#define OBJ_LOADER_H

#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "hittable_list.h"
#include "triangle.h"
#include "vec3.h"

inline bool load_obj(const std::string& filename, std::shared_ptr<material> mat, hittable_list& out_list) {
    std::ifstream in(filename);
    if (!in) return false;

    std::vector<point3> vertices;
    std::vector<vec3> texcoords; // use x,y for uv
    std::vector<vec3> normals;
    std::string line;

    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream ss(line);
        std::string type;
        ss >> type;
        if (type == "v") {
            double x,y,z;
            ss >> x >> y >> z;
            vertices.emplace_back(x,y,z);
        } else if (type == "vt") {
            double u,v;
            ss >> u >> v;
            texcoords.emplace_back(u,v,0);
        } else if (type == "vn") {
            double nx, ny, nz;
            ss >> nx >> ny >> nz;
            normals.emplace_back(nx, ny, nz);
        } else if (type == "f") {
            std::array<int,3> vid{};
            std::array<int,3> tid{};
            std::array<int,3> nid{};
            for (int i = 0; i < 3; ++i) {
                std::string vert;
                if (!(ss >> vert)) return false;
                // parse v/vt or v//vn or v
                size_t first_slash = vert.find('/');
                size_t second_slash = vert.find('/', first_slash == std::string::npos ? std::string::npos : first_slash + 1);
                if (first_slash == std::string::npos) {
                    vid[i] = std::stoi(vert) - 1;
                    tid[i] = -1;
                    nid[i] = -1;
                } else {
                    vid[i] = std::stoi(vert.substr(0, first_slash)) - 1;
                    if (second_slash == std::string::npos || second_slash == first_slash + 1) {
                        // v//vn or v/
                        tid[i] = -1;
                        if (second_slash != std::string::npos && second_slash + 1 < vert.size()) {
                            nid[i] = std::stoi(vert.substr(second_slash + 1)) - 1;
                        } else {
                            nid[i] = -1;
                        }
                    } else {
                        tid[i] = std::stoi(vert.substr(first_slash + 1, second_slash - first_slash - 1)) - 1;
                        if (second_slash + 1 < vert.size()) {
                            nid[i] = std::stoi(vert.substr(second_slash + 1)) - 1;
                        } else {
                            nid[i] = -1;
                        }
                    }
                }
            }

            std::array<vec3,3> uv = {vec3(0,0,0), vec3(1,0,0), vec3(0,1,0)};
            std::array<vec3,3> nrm = {vec3(0,0,0), vec3(0,0,0), vec3(0,0,0)};
            for (int i = 0; i < 3; ++i) {
                if (tid[i] >= 0 && tid[i] < static_cast<int>(texcoords.size())) {
                    uv[i] = texcoords[tid[i]];
                }
                if (nid[i] >= 0 && nid[i] < static_cast<int>(normals.size())) {
                    nrm[i] = normals[nid[i]];
                }
            }

            const auto& a = vertices[vid[0]];
            const auto& b = vertices[vid[1]];
            const auto& c = vertices[vid[2]];
            out_list.add(std::make_shared<triangle>(a, b, c, mat, uv, nrm));
        }
    }

    return true;
}

#endif

