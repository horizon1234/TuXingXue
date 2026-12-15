#include "Chapter06/Geometry.h"
#include "Chapter06/ObjReader.h"

#include <QTemporaryFile>
#include <QtTest>

// 纯 CPU 测试，无需创建窗口或 OpenGL 上下文。
class GeometryTest : public QObject
{
    Q_OBJECT

    // 对几何法线和顶点法线做点积，同时查出绕序反转和零面积三角形。
    static void checkWinding(const MeshData &mesh)
    {
        for (const auto index : mesh.indices)
            QVERIFY(index < mesh.vertices.size());

        for (size_t i = 0; i < mesh.indices.size(); i += 3) {
            const auto &a = mesh.vertices[mesh.indices[i]];
            const auto &b = mesh.vertices[mesh.indices[i + 1]];
            const auto &c = mesh.vertices[mesh.indices[i + 2]];
            const auto normal = QVector3D::crossProduct(b.position - a.position,
                                                        c.position - a.position);
            QVERIFY(QVector3D::dotProduct(normal, a.normal) > 0);
        }
    }

private slots:
    void spherePolesAndSeams()
    {
        const int n = 12;
        const auto mesh = makeSphere(n);
        QCOMPARE(mesh.vertices.size(), size_t((n + 1) * (n + 1)));
        QCOMPARE(mesh.indices.size(), size_t(6 * n * (n - 1)));
        checkWinding(mesh);

        for (const auto &vertex : mesh.vertices) {
            QCOMPARE(vertex.position, vertex.normal);
            QVERIFY(qAbs(vertex.position.length() - 1.0f) < 1e-5f);
        }

        // 接缝顶点空间位置相同，UV 的横坐标却相差 1，不能把二者合并。
        for (int row = 0; row <= n; ++row) {
            const auto &first = mesh.vertices[row * (n + 1)];
            const auto &last = mesh.vertices[row * (n + 1) + n];
            QCOMPARE(first.position, last.position);
            QCOMPARE(first.uv.x(), 0.0f);
            QCOMPARE(last.uv.x(), 1.0f);
        }
    }

    void torusRadiusAndWinding()
    {
        const int n = 16;
        const auto mesh = makeTorus(n, 0.25f);
        QCOMPARE(mesh.vertices.size(), size_t((n + 1) * (n + 1)));
        QCOMPARE(mesh.indices.size(), size_t(6 * n * n));
        checkWinding(mesh);
        for (const auto &vertex : mesh.vertices) {
            // 向法线反方向走一个管半径，应该落回半径 0.7 的主圆。
            const auto center = vertex.position - vertex.normal * 0.25f;
            QVERIFY(qAbs(center.y()) < 1e-5f);
            QVERIFY(qAbs(center.length() - 0.7f) < 1e-5f);
            QVERIFY(qAbs(vertex.normal.length() - 1.0f) < 1e-5f);
        }
        QVERIFY(makeTorus(n, 0.7f).vertices.empty());
        QVERIFY(makeSphere(2).vertices.empty());
    }

    void crystalUsesIndependentNormals()
    {
        QString error;
        const auto mesh = readObj(":/Chapter06/Crystal.obj.txt", error);
        QVERIFY2(error.isEmpty(), qPrintable(error));
        QCOMPARE(mesh.vertices.size(), size_t(16 * 3));
        QVERIFY(mesh.indices.empty());
        // 首面右角与第二面左角同位置，分别使用两套纹理坐标与法线。
        QCOMPARE(mesh.vertices[1].position, mesh.vertices[3].position);
        QVERIFY(mesh.vertices[1].normal != mesh.vertices[3].normal);
        QVERIFY(mesh.vertices[1].uv != mesh.vertices[3].uv);
    }

    void invalidIndexDiscardsPartialMesh()
    {
        QTemporaryFile file;
        QVERIFY(file.open());
        file.write("v 0 0 0\nv 1 0 0\nv 0 1 0\nvt 0 0\nvn 0 0 1\n");
        file.write("f 1/1/1 2/1/1 3/1/1\nf 1/1/1 2/1/1 4/1/1\n");
        file.close();

        QString error;
        const auto mesh = readObj(file.fileName(), error);
        QVERIFY(mesh.vertices.empty());
        QVERIFY(error.contains(QStringLiteral("第 7 行")));
    }
};

QTEST_GUILESS_MAIN(GeometryTest)
#include "GeometryTest.moc"
