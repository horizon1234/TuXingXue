#include "ObjReader.h"

#include <QFile>
#include <QStringList>
#include <cmath>

namespace {
// OBJ 的三张表独立编号。一个位置可能同时属于多个法线各异的面。
struct Tables
{
    std::vector<QVector3D> positions;
    std::vector<QVector2D> uvs;
    std::vector<QVector3D> normals;
};

// 只在通过范围检查后，才把从 1 开始的编号转换为 C++ 的下标。
template <typename T>
bool lookup(const std::vector<T> &table, const QString &field, T &result)
{
    bool ok = false;
    const int number = field.toInt(&ok);
    if (!ok || number <= 0 || size_t(number) > table.size())
        return false;
    result = table[number - 1];
    return true;
}

bool appendTriangle(const QStringList &fields, const Tables &tables, MeshData &mesh)
{
    if (fields.size() != 4)
        return false;

    for (int corner = 1; corner <= 3; ++corner) {
        const auto ids = fields[corner].split('/');
        Vertex vertex;
        if (ids.size() != 3
            || !lookup(tables.positions, ids[0], vertex.position)
            || !lookup(tables.uvs, ids[1], vertex.uv)
            || !lookup(tables.normals, ids[2], vertex.normal)) {
            return false;
        }

        // 教学版直接展开每个面角。若想做索引优化，须按三个编号共同去重。
        mesh.vertices.push_back(vertex);
    }
    return true;
}

bool appendAttribute(const QStringList &fields, Tables &tables)
{
    const QString &tag = fields.first();
    const int components = tag == "vt" ? 2 : 3;
    if (fields.size() != components + 1)
        return false;

    QVector3D value;
    for (int i = 0; i < components; ++i) {
        bool ok = false;
        value[i] = fields[i + 1].toFloat(&ok);
        if (!ok || !std::isfinite(value[i]))
            return false;
    }

    if (tag == "v") {
        tables.positions.push_back(value);
    } else if (tag == "vt") {
        tables.uvs.push_back(value.toVector2D());
    } else {
        // 零向量没有方向，不能参与后面的法线着色。
        if (value.isNull())
            return false;
        tables.normals.push_back(value.normalized());
    }
    return true;
}
} // namespace

MeshData readObj(const QString &path, QString &error)
{
    error.clear();
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        error = path + " · " + file.errorString();
        return {};
    }

    MeshData mesh;
    Tables tables;
    int lineNumber = 0;
    while (!file.atEnd()) {
        ++lineNumber;
        // 去掉行尾注释，并把制表符和连续空格合并为单个空格。
        const auto line = QString::fromUtf8(file.readLine()).section('#', 0, 0).simplified();
        if (line.isEmpty())
            continue;

        const auto fields = line.split(' ');
        const QString &tag = fields.first();
        if (tag == "f") {
            if (appendTriangle(fields, tables, mesh))
                continue;
        } else if (tag == "v" || tag == "vt" || tag == "vn") {
            if (appendAttribute(fields, tables))
                continue;
        } else {
            continue; // 教学子集忽略材质、组名等其他标签。
        }
        error = QStringLiteral("%1 第 %2 行无法解析，请检查坐标及三角面的 v/vt/vn 正索引。")
                    .arg(path).arg(lineNumber);
        return {};
    }
    if (mesh.vertices.empty())
        error = path + QStringLiteral(" 未找到三角面。");
    return mesh;
}
