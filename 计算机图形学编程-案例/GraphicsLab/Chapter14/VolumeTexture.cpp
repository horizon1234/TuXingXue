#include "VolumeTexture.h"

#include <random>
#include <vector>

bool VolumeTexture::create()
{
    constexpr int side = 64;
    constexpr int cell = 8;
    std::vector<unsigned char> voxels(side * side * side * 4);
    std::mt19937 random(1405); // 固定种子。切换实验或重新启动，看到的噪声场保持相同。

    for (int z = 0; z < side; ++z) {
        for (int y = 0; y < side; ++y) {
            for (int x = 0; x < side; ++x) {
                // x 变化最快。OpenGL 按行读取，再把连续的平面堆成一个体。
                const int base = 4 * ((z * side + y) * side + x);
                const int parity = (x / cell + y / cell + z / cell) % 2;
                voxels[base] = static_cast<unsigned char>(random() & 255u);
                voxels[base + 1] = parity * 255;
                voxels[base + 2] = (y / cell % 2) * 255;
                voxels[base + 3] = 255;
            }
        }
    }

    // 单级纹理使用线性过滤。三维采样在 8 个相邻体素之间插值。
    if (!m_texture.create())
        return false;
    m_texture.setFormat(QOpenGLTexture::RGBA8_UNorm);
    m_texture.setSize(side, side, side);
    m_texture.setMipLevels(1);
    m_texture.allocateStorage(QOpenGLTexture::RGBA, QOpenGLTexture::UInt8);
    if (!m_texture.isStorageAllocated())
        return false;

    m_texture.setData(QOpenGLTexture::RGBA, QOpenGLTexture::UInt8, voxels.data());
    m_texture.setWrapMode(QOpenGLTexture::Repeat);
    m_texture.setMinMagFilters(QOpenGLTexture::Linear, QOpenGLTexture::Linear);
    return true;
}
