#include "ShadowMap.h"

#include <QOpenGLContext>

ShadowMap::~ShadowMap()
{
    // 与当前章的着色器一起在渲染线程销毁。上下文失效时由驱动释放。
    if (m_target && QOpenGLContext::currentContext()) {
        glDeleteFramebuffers(1, &m_target);
        glDeleteTextures(1, &m_depth);
    }
}

bool ShadowMap::begin(int side)
{
    if (!m_target) {
        initializeOpenGLFunctions();
        glGenFramebuffers(1, &m_target);
        glGenTextures(1, &m_depth);
    }

    // Qt Quick 正绘制到自己的离屏缓冲，恢复时必须使用它原来的编号。
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &m_previous);
    glBindFramebuffer(GL_FRAMEBUFFER, m_target);
    glActiveTexture(GL_TEXTURE0);
    glBindSampler(0, 0);

    // 只在用户切换分辨率时重建存储。最近点采样让每次比较只读取一个深度值。
    if (side != m_side) {
        glBindTexture(GL_TEXTURE_2D, m_depth);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, side, side,
                     0, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
        const float farDepth[] = {1, 1, 1, 1};
        glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, farDepth);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, m_depth, 0);

        // 没有颜色附件，禁止读写颜色。若 FBO 不完整，先把 Qt 的绘制目标还回去。
        glDrawBuffer(GL_NONE);
        glReadBuffer(GL_NONE);
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            glBindFramebuffer(GL_FRAMEBUFFER, GLuint(m_previous));
            glBindTexture(GL_TEXTURE_2D, 0);
            return false;
        }
        m_side = side;
    }
    glBindTexture(GL_TEXTURE_2D, 0);
    glViewport(0, 0, m_side, m_side);
    glClear(GL_DEPTH_BUFFER_BIT);
    return true;
}

void ShadowMap::finish(QSize canvas)
{
    // 必须先换回相机缓冲，再采样刚刚写完的深度图，避免纹理反馈回路。
    glBindFramebuffer(GL_FRAMEBUFFER, GLuint(m_previous));
    glViewport(0, 0, canvas.width(), canvas.height());
    glBindTexture(GL_TEXTURE_2D, m_depth);
}
