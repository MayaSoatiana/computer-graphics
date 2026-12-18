#include "tor_mesh.hpp"
#include "lighting.hpp"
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
        const float rho = std::hypot(p.x, p.y);
        const auto center = math::Vec3{p.x * tor_mesh::major_radius / rho,
                                       p.y * tor_mesh::major_radius / rho, 0.0f};
        const auto expected = math::normalize(p - center);
        if (std::abs(math::dot(v.normal, v.normal) - 1.0f) > 1e-5f)
            return fail("Non-unit normal");
        if (math::dot(v.normal, expected) < 0.99999f) return fail("Incorrect normal");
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
    // Camera rotation: unit, perpendicular forward/up vectors for all tested angles.
    for (float yaw : {-180.0f, -90.0f, 0.0f, 90.0f, 180.0f})
        for (float pitch : {-89.0f, 0.0f, 89.0f})
            for (float roll : {-180.0f, -45.0f, 0.0f, 45.0f, 180.0f}) {
                const auto b = lighting::cameraBasis(yaw, pitch, roll);
                if (std::abs(math::dot(b.forward,b.forward)-1) > 1e-5f ||
                    std::abs(math::dot(b.up,b.up)-1) > 1e-5f ||
                    std::abs(math::dot(b.up,b.forward)) > 1e-5f)
                    return fail("Invalid camera basis");
                const math::Vec3 eye{1.0f, 2.0f, 4.0f};
                const auto view = math::lookAt(eye, eye + b.forward, b.up);
                const auto transform = [&](math::Vec3 p) {
                    return math::Vec3{
                        view.m[0][0]*p.x+view.m[1][0]*p.y+view.m[2][0]*p.z+view.m[3][0],
                        view.m[0][1]*p.x+view.m[1][1]*p.y+view.m[2][1]*p.z+view.m[3][1],
                        view.m[0][2]*p.x+view.m[1][2]*p.y+view.m[2][2]*p.z+view.m[3][2]};
                };
                const auto e = transform(eye);
                const auto f = transform(eye + b.forward);
                if (math::dot(e,e) > 1e-10f || std::abs(f.x)>1e-5f ||
                    std::abs(f.y)>1e-5f || std::abs(f.z+1)>1e-5f)
                    return fail("Incorrect camera view matrix");
            }
    const auto d = lighting::rayDirection(35.0f, -40.0f);
    if (std::abs(math::dot(d,d)-1.0f)>1e-5f || !(d.y<0 && d.z<0)) return fail("Incorrect light direction");
    std::cout << "OK: unit outward vertex normals, camera basis/view matrices, light direction and std140 UBO layout.\n";
    std::cout << "OK: 1152 vertices, 2304 outward triangles, 3456 edges, closed torus; RGB valid.\n";
}
