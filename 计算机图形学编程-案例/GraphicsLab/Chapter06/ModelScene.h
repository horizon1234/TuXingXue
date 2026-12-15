#pragma once

#include "Core/Mesh.h"
#include "Core/Scene.h"

// 三个实验共用一组着色器。相机只看到位置、法线和 UV，不关心几何数据来自哪里。
class ModelScene final : public Scene
{
public:
    void initialize() override;
    void draw(const Frame &frame) override;

private:
    void updateSurface(const Frame &frame);
    void drawWithEdges(Mesh &mesh, bool showEdges);

    QOpenGLShaderProgram m_program;
    Mesh m_surface;
    Mesh m_crystal;

    // 几何参数变化时才重建 VBO，逐帧旋转只需修改矩阵。
    int m_lesson = -1;
    int m_segments = 0;
    float m_radius = 0;
    bool m_indexed = false;
};
