#pragma once
#include <array>
#include <glm/glm.hpp>

struct Plane {
    glm::vec3 normal;
    float distance;

    void normalize() {
        float length = glm::length(normal);
        normal /= length;
        distance /= length;
    }
};

class ViewFrustum {
public:
    std::array<Plane, 6> m_planes;

    void Update(const glm::mat4& viewProjection) {
        m_planes[0].normal.x = viewProjection[0][3] + viewProjection[0][0];
        m_planes[0].normal.y = viewProjection[1][3] + viewProjection[1][0];
        m_planes[0].normal.z = viewProjection[2][3] + viewProjection[2][0];
        m_planes[0].distance = viewProjection[3][3] + viewProjection[3][0];

        m_planes[1].normal.x = viewProjection[0][3] - viewProjection[0][0];
        m_planes[1].normal.y = viewProjection[1][3] - viewProjection[1][0];
        m_planes[1].normal.z = viewProjection[2][3] - viewProjection[2][0];
        m_planes[1].distance = viewProjection[3][3] - viewProjection[3][0];

        m_planes[2].normal.x = viewProjection[0][3] + viewProjection[0][1];
        m_planes[2].normal.y = viewProjection[1][3] + viewProjection[1][1];
        m_planes[2].normal.z = viewProjection[2][3] + viewProjection[2][1];
        m_planes[2].distance = viewProjection[3][3] + viewProjection[3][1];

        m_planes[3].normal.x = viewProjection[0][3] - viewProjection[0][1];
        m_planes[3].normal.y = viewProjection[1][3] - viewProjection[1][1];
        m_planes[3].normal.z = viewProjection[2][3] - viewProjection[2][1];
        m_planes[3].distance = viewProjection[3][3] - viewProjection[3][1];

        m_planes[4].normal.x = viewProjection[0][3] + viewProjection[0][2];
        m_planes[4].normal.y = viewProjection[1][3] + viewProjection[1][2];
        m_planes[4].normal.z = viewProjection[2][3] + viewProjection[2][2];
        m_planes[4].distance = viewProjection[3][3] + viewProjection[3][2];

        m_planes[5].normal.x = viewProjection[0][3] - viewProjection[0][2];
        m_planes[5].normal.y = viewProjection[1][3] - viewProjection[1][2];
        m_planes[5].normal.z = viewProjection[2][3] - viewProjection[2][2];
        m_planes[5].distance = viewProjection[3][3] - viewProjection[3][2];

        for (auto& plane : m_planes) {
            plane.normalize();
        }
    }

    bool IsBoxVisible(const glm::vec3& min, const glm::vec3& max) const {
        for (const auto& plane : m_planes) {
            glm::vec3 positiveVertex = min;
            if (plane.normal.x >= 0) positiveVertex.x = max.x;
            if (plane.normal.y >= 0) positiveVertex.y = max.y;
            if (plane.normal.z >= 0) positiveVertex.z = max.z;

            if (glm::dot(plane.normal, positiveVertex) + plane.distance < 0) {
                return false;
            }
        }
        return true;
    }
};
