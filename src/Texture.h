#pragma once

#include <glad/glad.h>

#include <string>

class Texture {
public:
    // How the texture continues past UV 0..1. Mirrored flips every other tile, so a texture
    // whose opposite edges do not match still has no visible seam lines
    enum class Wrap {
        Repeat,
        MirroredRepeat,
    };

    explicit Texture(const std::string& path, Wrap wrap = Wrap::Repeat);
    ~Texture();

    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;

    void bind(int unit) const;
    bool hasAlpha() const;

private:
    GLuint id = 0;
    bool alpha = false;
};
