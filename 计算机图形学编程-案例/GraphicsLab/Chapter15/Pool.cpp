#include "WaterScene.h"

void WaterScene::drawAbove(const Frame &frame, bool mirror)
{
    glClearColor(0.58f, 0.82f, 0.98f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // 关于 y = 0 镜像。位置先变换再投影，相当于相机从水下看倒影。
    // 光照和条纹仍按原始世界坐标计算，避免镜像时移动光源。
    auto camera = m_camera;
    if (mirror)
        camera.scale(1.0f, -1.0f, 1.0f);
    m_pool.bind();
    m_pool.setUniformValue("camera", camera);
    m_pool.setUniformValue("field", 2);

    QMatrix4x4 sky;
    sky.translate(0, 16, -18);
    sky.rotate(90, 1, 0, 0);
    sky.scale(50, 1, 16);
    m_pool.setUniformValue("part", 0);
    m_pool.setUniformValue("model", sky);
    m_plane.draw();

    // 球的最低点与水面相切。竖环与浮球处于不同深度，可分别跟踪倒影。
    QMatrix4x4 ball;
    ball.translate(-0.88f, 0.74f, 0.13f);
    ball.rotate(-24, 0, 0, 1);
    ball.rotate(frame.time * 10, 0, 1, 0);
    ball.scale(0.74f);
    m_pool.setUniformValue("part", 1);
    m_pool.setUniformValue("model", ball);
    m_ball.draw();

    QMatrix4x4 ring;
    ring.translate(0.96f, 0.92f, -0.9f);
    ring.rotate(-22, 0, 1, 0);
    ring.rotate(90, 1, 0, 0);
    m_pool.setUniformValue("part", 2);
    m_pool.setUniformValue("model", ring);
    m_ring.draw();
    m_pool.release();
}

void WaterScene::drawBelow(const Frame &frame)
{
    // 透射图只含水下部分，远处清成与池水一致的颜色。
    glClearColor(0.035f, 0.34f, 0.46f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    QMatrix4x4 floor;
    const float depth = frame.lesson == Pool || frame.lesson == Caustics ? frame.value("depth") : 1.5f;
    floor.translate(0, -depth, 0);
    floor.scale(40);
    m_pool.bind();
    m_pool.setUniformValue("camera", m_camera);
    m_pool.setUniformValue("model", floor);
    m_pool.setUniformValue("part", 3);
    m_pool.setUniformValue("field", 2);
    m_pool.setUniformValue("time", frame.time);
    m_pool.setUniformValue("eye", m_eye);
    const float attenuation = frame.lesson == Caustics ? frame.value("attenuation") : 0.12f;
    m_pool.setUniformValue("attenuation", attenuation);
    m_pool.setUniformValue("caustics", frame.value("caustics"));
    m_plane.draw();
    m_pool.release();
}

void WaterScene::drawSurface(const Frame &frame)
{
    // 纹理单元编号 0、1 写进 sampler，纹理对象 ID 则在各单元分别绑定。
    const GLuint textures[] = {m_reflected->texture(), m_transmitted->texture()};
    for (int unit = 0; unit < 2; ++unit) {
        glActiveTexture(GL_TEXTURE0 + unit);
        glBindTexture(GL_TEXTURE_2D, textures[unit]);
    }

    m_surface.bind();
    m_surface.setUniformValue("reflection", 0);
    m_surface.setUniformValue("transmission", 1);
    m_surface.setUniformValue("field", 2);
    m_surface.setUniformValue("camera", m_camera);
    m_surface.setUniformValue("eye", m_eye);
    m_surface.setUniformValue("time", frame.time);
    m_surface.setUniformValue("reflectivity", frame.lesson == Pool ? frame.value("ratio") : 0.35f);
    m_surface.setUniformValue("strength", frame.lesson == Caustics ? 0.8f : frame.value("strength"));
    m_surface.setUniformValue("distort", frame.lesson == Caustics || frame.enabled("distort"));
    m_surface.setUniformValue("fresnel", frame.lesson == Caustics || frame.enabled("fresnel"));
    m_surface.setUniformValue("showNormals", frame.enabled("normals"));
    m_plane.draw();
    m_surface.release();

    for (int unit = 1; unit >= 0; --unit) {
        glActiveTexture(GL_TEXTURE0 + unit);
        glBindTexture(GL_TEXTURE_2D, 0);
    }
}
