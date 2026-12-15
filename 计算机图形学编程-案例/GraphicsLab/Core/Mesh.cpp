#include "Mesh.h"

#include <cstddef>

void Mesh::upload(const MeshData &data)
{
    initializeOpenGLFunctions();
    if (!m_vao.isCreated()) {
        m_vao.create();
        m_vertices.create();
    }

    QOpenGLVertexArrayObject::Binder bind(&m_vao);
    m_vertices.bind();
    m_vertices.allocate(data.vertices.data(), int(data.vertices.size() * sizeof(Vertex)));

    // 同一个 VBO 里交错存储位置、法线、UV 和颜色。步长是从一个顶点跨到
    // 下一个顶点的字节数。offsetof 可自动计入编译器可能插入的对齐填充。
    const auto attribute = [this](GLuint slot, int components, size_t offset) {
        glEnableVertexAttribArray(slot);
        glVertexAttribPointer(slot, components, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                              reinterpret_cast<const void *>(offset));
    };
    attribute(0, 3, offsetof(Vertex, position));
    attribute(1, 3, offsetof(Vertex, normal));
    attribute(2, 2, offsetof(Vertex, uv));
    attribute(3, 3, offsetof(Vertex, color));
    m_vertices.release();

    // 元素缓冲的绑定本身也是 VAO 状态，解绑 VAO 前不能 release() 它。
    m_indexed = !data.indices.empty();
    if (m_indexed) {
        if (!m_indices.isCreated())
            m_indices.create();
        m_indices.bind();
        m_indices.allocate(data.indices.data(), int(data.indices.size() * sizeof(unsigned int)));
    }
    m_count = int(m_indexed ? data.indices.size() : data.vertices.size());
}

void Mesh::draw(GLenum mode, int instances)
{
    if (m_count == 0 || instances <= 0)
        return;

    QOpenGLVertexArrayObject::Binder bind(&m_vao);
    // DrawArrays 数顶点，DrawElements 数索引。实例化版本额外指定要画几份。
    if (m_indexed) {
        if (instances == 1)
            glDrawElements(mode, m_count, GL_UNSIGNED_INT, nullptr);
        else
            glDrawElementsInstanced(mode, m_count, GL_UNSIGNED_INT, nullptr, instances);
    } else {
        if (instances == 1)
            glDrawArrays(mode, 0, m_count);
        else
            glDrawArraysInstanced(mode, 0, m_count, instances);
    }
}
