#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>

#include <vector>

// Shared by every mesh, so all shaders use the same attribute locations:
// 0 = position, 1 = normal, 2 = uv
struct Vertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 uv;
};

static_assert(sizeof(Vertex) == 8 * sizeof(float), "Vertex must be tightly packed");

class Mesh {
public:
    Mesh(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices);
    ~Mesh();

    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;
    Mesh(Mesh&& other) noexcept;
    Mesh& operator=(Mesh&& other) noexcept;

    void draw() const;

private:
    GLuint VAO = 0;
    GLuint VBO = 0;
    GLuint EBO = 0;
    GLsizei indexCount = 0;
};
