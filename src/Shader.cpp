/**
 * Shader — GLSL program built from a vertex and a fragment shader file.
 * Reports file, compile and link errors as std::runtime_error with the file path.
 */

#include "Shader.h"

#include <glm/gtc/type_ptr.hpp>

#include <fstream>
#include <sstream>
#include <stdexcept>

namespace {

std::string readFile(const std::string& path) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("Cannot open shader file: " + path);
    }
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

// Inserts the defines after the first line: GLSL requires #version to come before anything else
std::string withDefines(const std::string& source, const std::string& defines, const std::string& path) {
    if (defines.empty()) {
        return source;
    }
    std::size_t firstLineEnd = source.find('\n');
    if (source.rfind("#version", 0) != 0 || firstLineEnd == std::string::npos) {
        throw std::runtime_error("Shader with defines must start with a #version line: " + path);
    }
    return source.substr(0, firstLineEnd + 1) + defines + source.substr(firstLineEnd + 1);
}

// Compiles one shader stage; on error deletes it and throws with the driver log.
GLuint compileShader(GLenum type, const std::string& source, const std::string& path) {
    GLuint shader = glCreateShader(type);
    const char* sourcePtr = source.c_str();
    glShaderSource(shader, 1, &sourcePtr, nullptr);
    glCompileShader(shader);

    GLint success = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (success == GL_FALSE) {
        GLint logLength = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLength);
        std::string log(static_cast<std::size_t>(logLength), '\0');
        glGetShaderInfoLog(shader, logLength, nullptr, log.data());
        glDeleteShader(shader);
        throw std::runtime_error("Failed to compile shader " + path + ":\n" + log);
    }
    return shader;
}

}

// Reads, compiles and links both stages. Nothing is leaked if a step throws.
Shader::Shader(const std::string& vertexPath, const std::string& fragmentPath, const std::string& fragmentDefines) {
    std::string vertexSource = readFile(vertexPath);
    std::string fragmentSource = withDefines(readFile(fragmentPath), fragmentDefines, fragmentPath);

    GLuint vertexShader = compileShader(GL_VERTEX_SHADER, vertexSource, vertexPath);
    GLuint fragmentShader = 0;
    try {
        fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragmentSource, fragmentPath);
    } catch (...) {
        glDeleteShader(vertexShader);
        throw;
    }

    id = glCreateProgram();
    glAttachShader(id, vertexShader);
    glAttachShader(id, fragmentShader);
    glLinkProgram(id);
    // The linked program keeps what it needs; the shader objects are no longer used
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    GLint success = GL_FALSE;
    glGetProgramiv(id, GL_LINK_STATUS, &success);
    if (success == GL_FALSE) {
        GLint logLength = 0;
        glGetProgramiv(id, GL_INFO_LOG_LENGTH, &logLength);
        std::string log(static_cast<std::size_t>(logLength), '\0');
        glGetProgramInfoLog(id, logLength, nullptr, log.data());
        glDeleteProgram(id);
        throw std::runtime_error("Failed to link shader program (" + vertexPath + ", " + fragmentPath + "):\n" + log);
    }
}

Shader::~Shader() {
    glDeleteProgram(id);
}

void Shader::use() const {
    glUseProgram(id);
}

// Uniform setters. A missing uniform has location -1, which OpenGL silently ignores.
void Shader::setInt(const std::string& name, int value) const {
    glUniform1i(glGetUniformLocation(id, name.c_str()), value);
}

void Shader::setFloat(const std::string& name, float value) const {
    glUniform1f(glGetUniformLocation(id, name.c_str()), value);
}

void Shader::setVec2(const std::string& name, const glm::vec2& value) const {
    glUniform2fv(glGetUniformLocation(id, name.c_str()), 1, glm::value_ptr(value));
}

void Shader::setVec3(const std::string& name, const glm::vec3& value) const {
    glUniform3fv(glGetUniformLocation(id, name.c_str()), 1, glm::value_ptr(value));
}

void Shader::setMat3(const std::string& name, const glm::mat3& value) const {
    glUniformMatrix3fv(glGetUniformLocation(id, name.c_str()), 1, GL_FALSE, glm::value_ptr(value));
}

void Shader::setMat4(const std::string& name, const glm::mat4& value) const {
    // GLM is column-major like GLSL, so no transpose
    glUniformMatrix4fv(glGetUniformLocation(id, name.c_str()), 1, GL_FALSE, glm::value_ptr(value));
}
