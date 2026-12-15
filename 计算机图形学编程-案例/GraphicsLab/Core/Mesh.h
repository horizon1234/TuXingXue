#pragma once

#include <QOpenGLBuffer>
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLVertexArrayObject>
#include <QVector2D>
#include <QVector3D>
#include <vector>

// 属性编号与着色器的 layout(location = ...) 一一对应。位置以外的属性可以省略。
struct Vertex
{
    QVector3D position;                     // 0
    QVector3D normal = {0, 0, 1};            // 1
    QVector2D uv = {};                       // 2
    QVector3D color = {1, 1, 1};             // 3
};

// 索引为空时，每三个顶点就能独立构成一个三角形，也可以在 draw 时改用线或点。
struct MeshData
{
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
};

// CPU 数据上传后可释放。VAO 记住属性布局，VBO 和可选的 EBO 保存实际数据。
class Mesh : protected QOpenGLFunctions_3_3_Core
{
public:
    void upload(const MeshData &data);
    void draw(GLenum mode = GL_TRIANGLES, int instances = 1);

private:
    QOpenGLVertexArrayObject m_vao;
    QOpenGLBuffer m_vertices;
    QOpenGLBuffer m_indices{QOpenGLBuffer::IndexBuffer};
    int m_count = 0;
    bool m_indexed = false;
};
