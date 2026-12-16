/**
 * Texture — 2D texture loaded from an image file (JPG or PNG) by stb_image.
 * Repeats (plain or mirrored) in both directions and uses mipmaps. Reports a missing or broken file
 * as std::runtime_error with the file path.
 */

#include "Texture.h"

// Only the formats the assets use, so less of stb_image is compiled
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#include <stb_image.h>

#include <stdexcept>

// Loads the image, uploads it with a full mipmap chain and frees the CPU copy.
Texture::Texture(const std::string& path, Wrap wrap) {
    // Image rows go top to bottom, OpenGL expects v = 0 at the bottom
    stbi_set_flip_vertically_on_load(true);

    int width = 0;
    int height = 0;
    int fileChannels = 0;
    // Always 4 channels, so every row is 4-byte aligned (the GL default unpack alignment)
    unsigned char* pixels = stbi_load(path.c_str(), &width, &height, &fileChannels, 4);
    if (pixels == nullptr) {
        throw std::runtime_error("Cannot load texture " + path + ": " + stbi_failure_reason());
    }
    // Gray + alpha has 2 channels, RGBA has 4
    alpha = fileChannels == 2 || fileChannels == 4;

    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    // Opaque images are stored without the alpha channel to save GPU memory
    GLint internalFormat = alpha ? GL_RGBA8 : GL_RGB8;
    glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    stbi_image_free(pixels);

    GLint wrapMode = wrap == Wrap::MirroredRepeat ? GL_MIRRORED_REPEAT : GL_REPEAT;
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrapMode);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrapMode);
    // Mipmaps keep far, tilted surfaces (floor, ceiling) from shimmering
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glGenerateMipmap(GL_TEXTURE_2D);
}

Texture::~Texture() {
    glDeleteTextures(1, &id);
}

void Texture::bind(int unit) const {
    glActiveTexture(GL_TEXTURE0 + static_cast<GLenum>(unit));
    glBindTexture(GL_TEXTURE_2D, id);
}

bool Texture::hasAlpha() const {
    return alpha;
}
