#include "effects.h"
#include <QPainter>
#include <algorithm>
#include <cmath>
#include <map>
#include <tuple>

namespace Effects {
namespace {
constexpr float Pi = 3.14159265358979323846f;
float clamp(float x, float lo = 0, float hi = 1) { return std::max(lo, std::min(hi, x)); }
QVector3D unit(QVector3D v, QVector3D fallback = {0, 1, 0}) {
    return v.lengthSquared() > 1e-14f ? v.normalized() : fallback;
}
QColor mix(const QColor &a, const QColor &b, float t) {
    t = clamp(t);
    return QColor::fromRgbF(clamp(a.redF() * (1-t) + b.redF()*t),
                            clamp(a.greenF() * (1-t) + b.greenF()*t),
                            clamp(a.blueF() * (1-t) + b.blueF()*t));
}
QColor lit(const Soft3D::Fragment &f, const Soft3D::Settings &s,
           QVector3D n, float visibility = 1, const QVector3D *directionalLight = nullptr) {
    n = unit(n);
    const QVector3D l = directionalLight ? *directionalLight : unit(s.lightPosition - f.worldPosition);
    const QVector3D v = unit(f.viewDirection);
    const float diffuse = std::max(0.f, QVector3D::dotProduct(n, l));
    const float specular = diffuse > 0 ? std::pow(std::max(0.f,
        QVector3D::dotProduct(unit(l+v), n)), 48.f) : 0;
    const float material = .18f + visibility * .76f * diffuse;
    const float highlight = visibility * .22f * specular;
    return QColor::fromRgbF(clamp(f.baseColor.redF()*material+highlight),
                            clamp(f.baseColor.greenF()*material+highlight),
                            clamp(f.baseColor.blueF()*material+highlight));
}
QColor faceColor(int face, QVector2D uv) {
    static const QColor colors[] = {QColor(230,85,75), QColor(80,185,205),
        QColor(105,170,245), QColor(175,125,75), QColor(120,205,125), QColor(185,110,225)};
    const float u = clamp(uv.x()), v = clamp(uv.y());
    QColor color = Soft3D::scaleColor(colors[std::clamp(face,0,5)], .66f + .34f*(1-v));
    // Six colored grid faces, with a bright circular center landmark.
    const float gu = u*8-std::floor(u*8), gv = v*8-std::floor(v*8);
    if (gu < .035f || gv < .035f) color = mix(color, QColor(20,32,52), .55f);
    if ((u-.5f)*(u-.5f)+(v-.5f)*(v-.5f) < .006f) color = mix(color, Qt::white, .8f);
    return color;
}
QImage cubeAtlas() {
    constexpr int tile = 128;
    QImage image(tile*3, tile*2, QImage::Format_RGB32);
    for (int f=0; f<6; ++f) for(int y=0;y<tile;++y) for(int x=0;x<tile;++x)
        image.setPixelColor((f%3)*tile+x,(f/3)*tile+y,faceColor(f,{(x+.5f)/tile,(y+.5f)/tile}));
    QPainter painter(&image);
    QFont font = painter.font(); font.setPixelSize(20); font.setBold(true); painter.setFont(font);
    const char *names[] = {"+X", "-X", "+Y", "-Y", "+Z", "-Z"};
    for(int f=0;f<6;++f) {
        QRect box((f%3)*tile+6,(f/3)*tile+5,40,27);
        painter.fillRect(box,QColor(15,25,42,190)); painter.setPen(Qt::white);
        painter.drawText(box,Qt::AlignCenter,QString::fromLatin1(names[f]));
    }
    return image;
}
QImage normalImage(float strength) {
    QImage image(256,256,QImage::Format_RGB32);
    for(int y=0;y<image.height();++y) for(int x=0;x<image.width();++x) {
        auto n = normalMapVector({x/255.f,y/255.f},strength);
        image.setPixelColor(x,y,QColor::fromRgbF(n.x()*.5f+.5f,n.y()*.5f+.5f,n.z()*.5f+.5f));
    }
    return image;
}

struct PositionKey {
    long long x,y,z;
    bool operator<(const PositionKey &b) const { return std::tie(x,y,z)<std::tie(b.x,b.y,b.z); }
    bool operator==(const PositionKey &b) const { return x==b.x && y==b.y && z==b.z; }
};
PositionKey key(const QVector3D &v) {
    return {std::llround(v.x()*100000),std::llround(v.y()*100000),std::llround(v.z()*100000)};
}
using Face = std::array<QVector3D,3>;
struct BoundaryEdge { QVector3D a,b; int count=0; };
std::vector<Face> shadowVolume(const Soft3D::Scene &scene, const Soft3D::Settings &s) {
    // Cancel edges of adjacent light-facing triangles. Remaining edges form the silhouette.
    std::map<std::tuple<int,PositionKey,PositionKey>,BoundaryEdge> edges;
    std::vector<Face> faces;
    const float extrusion = std::max(100.f,s.farPlane*4);
    auto farPoint = [&](QVector3D p) { return p+(p-s.lightPosition)*extrusion; };
    for(const auto &triangle:Soft3D::flatten(scene)) {
        if(triangle.objectId == 0) continue; // The receiving ground does not cast a volume.
        Face p{triangle.vertices[0].position,triangle.vertices[1].position,triangle.vertices[2].position};
        QVector3D n = QVector3D::crossProduct(p[1]-p[0],p[2]-p[0]);
        if(n.lengthSquared()<1e-12f || QVector3D::dotProduct(n,s.lightPosition-p[0])<=0) continue;
        faces.push_back(p); // Closed near cap.
        faces.push_back({farPoint(p[2]),farPoint(p[1]),farPoint(p[0])}); // Closed far cap.
        for(int i=0;i<3;++i) {
            QVector3D a=p[i], b=p[(i+1)%3]; PositionKey ka=key(a),kb=key(b);
            const int orientation = ka<kb ? 1 : -1;
            if(kb<ka) std::swap(ka,kb);
            auto &edge=edges[{triangle.objectId,ka,kb}];
            edge.count+=orientation;
            if(orientation>0) {edge.a=a;edge.b=b;} else {edge.a=b;edge.b=a;}
        }
    }
    for(const auto &entry:edges) {
        auto edge=entry.second;
        if(edge.count==0) continue;
        if(edge.count<0) std::swap(edge.a,edge.b);
        const auto ea=farPoint(edge.a),eb=farPoint(edge.b);
        faces.push_back({edge.b,edge.a,ea});
        faces.push_back({edge.b,ea,eb});
    }
    return faces;
}
struct ScreenPoint { double x,y,iz; };
double edgeFunction(const ScreenPoint &a,const ScreenPoint &b,double x,double y) {
    return (b.x-a.x)*(y-a.y)-(b.y-a.y)*(x-a.x);
}
bool topLeft(const ScreenPoint &a,const ScreenPoint &b) {
    const double dy=b.y-a.y,dx=b.x-a.x;
    return dy<0 || (std::abs(dy)<1e-10 && dx>0);
}
std::vector<int> stencilBuffer(const Soft3D::Scene &scene,const Soft3D::Settings &s,
                               const Soft3D::Result &baseline) {
    const int width=s.width,height=s.height;
    std::vector<int> stencil(width*height,0);
    for(const Face &face:shadowVolume(scene,s)) {
        std::vector<Soft3D::Vertex> polygon;
        for(auto p:face) polygon.push_back({Soft3D::toCamera(p,s.camera),{}, {}});
        // Z-fail needs the far cap even beyond the camera's far plane. Only clip
        // the near plane; discarded fragments are closer than every scene pixel.
        polygon=Soft3D::clipPolygon(polygon,{0,0,1},-s.nearPlane);
        for(size_t i=1;i+1<polygon.size();++i) {
            std::array<ScreenPoint,3> p;
            const QVector3D cameraPoints[]={polygon[0].position,polygon[i].position,polygon[i+1].position};
            for(int j=0;j<3;++j) {
                const QPointF q=Soft3D::project(cameraPoints[j],s);
                p[j]={q.x(),q.y(),1.0/cameraPoints[j].z()};
            }
            double area=edgeFunction(p[0],p[1],p[2].x,p[2].y);
            if(std::abs(area)<1e-10) continue;
            const int orientation=area>0?1:-1;
            if(area<0) {std::swap(p[1],p[2]);area=-area;}
            const int x0=std::max(0,int(std::ceil(std::min({p[0].x,p[1].x,p[2].x})-.5)));
            const int x1=std::min(width-1,int(std::floor(std::max({p[0].x,p[1].x,p[2].x})-.5)));
            const int y0=std::max(0,int(std::ceil(std::min({p[0].y,p[1].y,p[2].y})-.5)));
            const int y1=std::min(height-1,int(std::floor(std::max({p[0].y,p[1].y,p[2].y})-.5)));
            const bool tl0=topLeft(p[1],p[2]),tl1=topLeft(p[2],p[0]),tl2=topLeft(p[0],p[1]);
            for(int y=y0;y<=y1;++y) for(int x=x0;x<=x1;++x) {
                const double e0=edgeFunction(p[1],p[2],x+.5,y+.5),
                    e1=edgeFunction(p[2],p[0],x+.5,y+.5),e2=edgeFunction(p[0],p[1],x+.5,y+.5);
                auto inside=[](double e,bool tl){return e>1e-8 || (std::abs(e)<=1e-8 && tl);};
                if(!inside(e0,tl0)||!inside(e1,tl1)||!inside(e2,tl2)) continue;
                const size_t index=size_t(y)*width+x;
                if(baseline.inverseDepth[index]<=0) continue;
                double iz;
                if(s.orthographic) {
                    const double z=(e0/p[0].iz+e1/p[1].iz+e2/p[2].iz)/area;
                    iz=1/z;
                } else iz=(e0*p[0].iz+e1*p[1].iz+e2*p[2].iz)/area;
                // A LESS depth test fails at equality too. Include a coincident
                // light-facing near cap so it cancels its far-cap crossing:
                // excluding it would falsely shadow the caster's lit surface.
                // The tolerance covers floating-point disagreement between the
                // scene's float rasterizer and this double volume rasterizer.
                if(iz<=baseline.inverseDepth[index]+1e-6) stencil[index]+=orientation;
            }
        }
    }
    return stencil;
}
Soft3D::Settings shadowCamera(const Soft3D::Scene &scene,const Soft3D::Settings &s) {
    QVector3D lo(1e9f,1e9f,1e9f),hi(-1e9f,-1e9f,-1e9f);
    const auto triangles=Soft3D::flatten(scene);
    for(const auto &t:triangles) for(auto v:t.vertices) {
        for(int i=0;i<3;++i) {lo[i]=std::min(lo[i],v.position[i]);hi[i]=std::max(hi[i],v.position[i]);}
    }
    QVector3D center=(lo+hi)*.5f;
    const float radius=std::max(2.f,(hi-lo).length()*.5f);
    QVector3D towardLight=unit(s.lightPosition-center,{-.3f,.9f,-.2f});
    if(std::abs(towardLight.y())>.999f) towardLight=unit(towardLight+QVector3D(.001f,0,.001f));
    Soft3D::Settings light=s;
    light.width=light.height=384;
    light.camera={center+towardLight*(radius*2+5),center};
    light.nearPlane=.05f; light.farPlane=radius*5+20;
    light.orthographic=true; light.culling=false; light.depthTest=true; light.clipping=true;
    float extent=1;
    for(const auto &t:triangles) for(auto v:t.vertices) {
        auto p=Soft3D::toCamera(v.position,light.camera);
        extent=std::max(extent,std::max(std::abs(p.x()),std::abs(p.y())));
    }
    light.orthoSize=extent*2.08f;
    light.shading=Soft3D::Shading::Depth;
    return light;
}
float shadowVisibility(QVector3D point,QVector3D normal,const Soft3D::Settings &light,
                       const Soft3D::Result &map,float bias,bool pcf) {
    const auto cameraPoint=Soft3D::toCamera(point,light.camera);
    if(cameraPoint.z()<=0) return 1;
    const auto screen=Soft3D::project(cameraPoint,light);
    const auto lightNormal=Soft3D::toCamera(point+normal,light.camera)-cameraPoint;
    const float texelWorld=light.orthoSize/light.height;
    const int x=int(std::floor(screen.x())),y=int(std::floor(screen.y()));
    const int radius=pcf?1:0;
    float litSamples=0,total=0;
    for(int dy=-radius;dy<=radius;++dy) for(int dx=-radius;dx<=radius;++dx) {
        ++total;
        const int xx=x+dx,yy=y+dy;
        if(xx<0||yy<0||xx>=light.width||yy>=light.height) {++litSamples;continue;}
        const float inverseZ=map.inverseDepth[size_t(yy)*light.width+xx];
        // Evaluate the receiver's tangent plane at each sampled texel center.
        // Otherwise a sloping flat floor can shadow itself merely because the
        // camera fragment and the nearest shadow texel are at different XYs.
        float receiverZ=cameraPoint.z();
        if(std::abs(lightNormal.z())>.04f) {
            const float deltaX=(xx+.5f-screen.x())*texelWorld;
            const float deltaY=-(yy+.5f-screen.y())*texelWorld;
            receiverZ-=(lightNormal.x()*deltaX+lightNormal.y()*deltaY)/lightNormal.z();
        }
        if(inverseZ<=0 || receiverZ-std::max(0.f,bias)<=1.f/inverseZ) ++litSamples;
    }
    return litSamples/total;
}
} // namespace

QVector3D normalMapVector(const QVector2D &uv,float strength) {
    const float u=uv.x()*2*Pi*7, v=uv.y()*2*Pi*7;
    // Derivatives of a periodic height field, encoded as a tangent-space normal.
    return unit({-.42f*strength*std::cos(u)*std::sin(v),
                 -.42f*strength*std::sin(u)*std::cos(v),1},{0,0,1});
}
QVector3D tangentToWorld(const QVector3D &sample,const QVector3D &normal,
                       const QVector3D &tangent,const QVector3D &bitangent) {
    const auto n=unit(normal);
    auto t=tangent-n*QVector3D::dotProduct(n,tangent);
    if(t.lengthSquared()<1e-10f) t=QVector3D::crossProduct(std::abs(n.y())<.9f?QVector3D(0,1,0):QVector3D(1,0,0),n);
    t.normalize();
    auto b=QVector3D::crossProduct(n,t);
    if(QVector3D::dotProduct(b,bitangent)<0) b=-b;
    return unit(t*sample.x()+b*sample.y()+n*sample.z());
}
QVector3D reflectedDirection(const QVector3D &incident,const QVector3D &normal) {
    const auto n=unit(normal);
    return unit(incident-n*(2*QVector3D::dotProduct(incident,n)),{0,0,1});
}
CubeCoordinate cubeCoordinate(const QVector3D &direction) {
    const auto d=unit(direction,{0,0,1});
    const float ax=std::abs(d.x()),ay=std::abs(d.y()),az=std::abs(d.z());
    int face=0;float u=0,v=0,m=1;
    if(ax>=ay && ax>=az) {m=ax;if(d.x()>0){face=0;u=-d.z();v=-d.y();}else{face=1;u=d.z();v=-d.y();}}
    else if(ay>=az) {m=ay;if(d.y()>0){face=2;u=d.x();v=d.z();}else{face=3;u=d.x();v=-d.z();}}
    else {m=az;if(d.z()>0){face=4;u=d.x();v=-d.y();}else{face=5;u=-d.x();v=-d.y();}}
    return {face,{clamp((u/m+1)*.5f),clamp((v/m+1)*.5f)}};
}
QColor sampleEnvironment(const QVector3D &direction) {
    const auto c=cubeCoordinate(direction);return faceColor(c.face,c.uv);
}
Result render(const Soft3D::Scene &scene,const Soft3D::Settings &s,const Settings &effects) {
    Result result;
    Soft3D::Settings camera=s;
    camera.shading=Soft3D::Shading::Phong;
    if(effects.mode==NormalMapping) {
        result.diagnostic=normalImage(effects.enabled?effects.strength:0);
        result.frame=Soft3D::render(scene,camera,[&](const Soft3D::Fragment &f){
            auto n=f.worldNormal;
            if(effects.enabled && effects.strength!=0) n=tangentToWorld(normalMapVector(f.uv,effects.strength),n,f.worldTangent,f.worldBitangent);
            return lit(f,camera,n);
        });
        result.description=QStringLiteral("程序化高度场 → 切线空间法线 → UV 导数生成的 TBN → 逐像素光照；几何轮廓不变。");
    } else if(effects.mode==Environment) {
        result.diagnostic=cubeAtlas();
        result.frame=Soft3D::render(scene,camera,[&](const Soft3D::Fragment &f){
            QColor base=lit(f,camera,f.worldNormal);
            if(!effects.enabled || f.objectId==0) return base;
            const auto reflection=reflectedDirection(-unit(f.viewDirection),f.worldNormal);
            return mix(base,sampleEnvironment(reflection),clamp(.82f*effects.strength));
        });
        result.description=QStringLiteral("反射向量 R = I − 2(N·I)N；按绝对值最大的方向分量选择六面立方体环境纹理。");
    } else if(effects.mode==StencilShadows) {
        QImage ambient(camera.width,camera.height,QImage::Format_RGB32);
        ambient.fill(camera.background);
        result.frame=Soft3D::render(scene,camera,[&](const Soft3D::Fragment &f){
            ambient.setPixelColor(f.x,f.y,Soft3D::scaleColor(f.baseColor,.18f));
            return lit(f,camera,f.worldNormal);
        });
        auto stencil=stencilBuffer(scene,camera,result.frame);
        result.diagnostic=QImage(camera.width,camera.height,QImage::Format_RGB32);
        for(int y=0;y<camera.height;++y) for(int x=0;x<camera.width;++x) {
            const size_t i=size_t(y)*camera.width+x;
            const bool shadow=stencil[i]!=0 && result.frame.inverseDepth[i]>0;
            result.diagnostic.setPixelColor(x,y,shadow?QColor(225,85,110):QColor(29,43,65));
            if(shadow && effects.enabled) {
                ++result.shadowPixels;
                // The occluder removes direct diffuse/specular illumination;
                // the same ambient term remains in light and shadow.
                result.frame.image.setPixelColor(x,y,ambient.pixelColor(x,y));
            }
        }
        result.description=QStringLiteral("点光源轮廓边挤出闭合阴影体；近/远封盖 + z-fail 模板计数；计数非零的可见表面处于阴影中。");
    } else {
        const auto light=shadowCamera(scene,camera);
        const auto lightDirection=unit(light.camera.position-light.camera.target);
        const auto map=Soft3D::render(scene,light);
        result.diagnostic=Soft3D::depthImage(map);
        std::vector<float> visibility(size_t(camera.width)*camera.height,1);
        result.frame=Soft3D::render(scene,camera,[&](const Soft3D::Fragment &f){
            float v=1;
            if(effects.enabled) v=shadowVisibility(f.worldPosition,f.worldNormal,light,map,effects.bias,effects.pcf);
            visibility[size_t(f.y)*camera.width+f.x]=v;
            return lit(f,camera,f.worldNormal,v,&lightDirection);
        });
        for(size_t i=0;i<visibility.size();++i) if(result.frame.inverseDepth[i]>0 && visibility[i]<.999f) ++result.shadowPixels;
        result.description=QStringLiteral("方向光正交深度图；接收面斜率校正后在光源相机 Z 空间比较，bias 为世界长度；可选 3×3 PCF 过滤。");
    }
    return result;
}
} // namespace Effects
