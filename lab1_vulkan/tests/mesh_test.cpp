#include "tor_mesh.hpp"
#include <cmath>
#include <iostream>
#include <map>
#include <utility>

int main() {
    const auto m = tor_mesh::generate();
    auto fail = [](const char* msg) { std::cerr << msg << '\n'; return 1; };
    if (m.vertices.size() != 1152 || m.indices.size() != 6912) return fail("Unexpected mesh size");
    for (const auto& v : m.vertices) {
        const auto p = v.position;
        const float d = std::hypot(p.x, p.y) - tor_mesh::major_radius;
        if (std::abs(std::hypot(d, p.z) - tor_mesh::minor_radius) > 1e-5f) return fail("Vertex not on torus");
        for (float c : {v.color.x, v.color.y, v.color.z})
            if (!(c >= 0.15f && c <= 1.0f)) return fail("Invalid color");
    }
    std::map<std::pair<uint16_t, uint16_t>, int> edges;
    for (size_t i = 0; i < m.indices.size(); i += 3) {
        auto a = m.indices[i], b = m.indices[i+1], c = m.indices[i+2];
        if (a >= m.vertices.size() || b >= m.vertices.size() || c >= m.vertices.size()) return fail("Index out of bounds");
        for (auto e : {std::pair{a,b}, std::pair{b,c}, std::pair{c,a}}) {
            if (e.first > e.second) std::swap(e.first, e.second);
            ++edges[e];
        }
        const auto p = m.vertices[a].position, q = m.vertices[b].position, r = m.vertices[c].position;
        const auto center = (p+q+r)*(1.0f/3.0f);
        const float rho = std::hypot(center.x, center.y);
        const auto outward = center - math::Vec3{center.x * tor_mesh::major_radius / rho, center.y * tor_mesh::major_radius / rho, 0};
        if (!(math::dot(math::cross(q-p, r-p), outward) > 0)) return fail("Degenerate or inward triangle");
    }
    for (const auto& [edge, count] : edges) if (count != 2) return fail("Open or nonmanifold seam");
    if (m.vertices.size() + m.indices.size()/3 != edges.size()) return fail("Unexpected Euler characteristic");
    std::cout << "OK: 1152 vertices, 2304 outward triangles, 3456 edges, closed torus; RGB valid.\n";
}
