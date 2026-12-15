#include "softwarerenderer.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace Soft3D {
namespace {
constexpr float Pi = 3.14159265358979323846f;
constexpr float Epsilon = 1e-6f;
float dot(const QVector3D &a, const QVector3D &b) { return QVector3D::dotProduct(a, b); }
QVector3D cross(const QVector3D &a, const QVector3D &b) { return QVector3D::crossProduct(a, b); }
QVector3D unit(const QVector3D &v, const QVector3D &fallback = {0, 1, 0}) {
    return v.lengthSquared() > Epsilon * Epsilon ? v.normalized() : fallback;
}
struct Basis { QVector3D right, up, forward; };
Basis cameraBasis(const Camera &camera) {
    const auto f = unit(camera.target - camera.position, {0, 0, 1});
    const auto referenceUp = std::abs(f.y()) > .999f ? QVector3D(0, 0, -1) : QVector3D(0, 1, 0);
    const auto r = unit(cross(referenceUp, f), {1, 0, 0});
    return {r, unit(cross(f, r)), f};
}
Vertex mixVertex(const Vertex &a, const Vertex &b, float t) {
    return {a.position + (b.position - a.position) * t,
            a.normal + (b.normal - a.normal) * t,
            a.uv + (b.uv - a.uv) * t};
}
// Clipping keeps camera-space positions and world-space shader attributes together.
struct ClipVertex {
    QVector3D camera, world, normal;
    QVector2D uv;
    float intensity = 1;
};
ClipVertex interpolate(const ClipVertex &a, const ClipVertex &b, float t) {
    return {a.camera + (b.camera-a.camera)*t, a.world + (b.world-a.world)*t,
            a.normal + (b.normal-a.normal)*t, a.uv + (b.uv-a.uv)*t,
            a.intensity + (b.intensity-a.intensity)*t};
}
std::vector<ClipVertex> clipAttributes(const std::vector<ClipVertex> &in,
                                       const QVector3D &normal, float d) {
    std::vector<ClipVertex> out;
    if (in.empty()) return out;
    auto previous = in.back();
    float previousDistance = dot(previous.camera, normal) + d;
    for (const auto &current : in) {
        const float distance = dot(current.camera, normal) + d;
        const bool previousInside = previousDistance >= 0, inside = distance >= 0;
        if (inside != previousInside) {
            const float t = previousDistance / (previousDistance-distance);
            out.push_back(interpolate(previous, current, t));
        }
        if (inside) out.push_back(current);
        previous = current;
        previousDistance = distance;
    }
    return out;
}
QVector3D rgb(const QColor &color) { return {float(color.redF()),float(color.greenF()),float(color.blueF())}; }
QColor color(const QVector3D &value) {
    return QColor::fromRgbF(std::clamp(value.x(),0.f,1.f), std::clamp(value.y(),0.f,1.f),
                           std::clamp(value.z(),0.f,1.f));
}
const std::vector<QImage> &texturePyramid() {
    static const auto levels = [] {
        std::vector<QImage> result;
        QImage base(256,256,QImage::Format_RGB32);
        for (int y=0;y<256;++y) for (int x=0;x<256;++x) {
            const bool grid = x%32 < 2 || y%32 < 2;
            base.setPixelColor(x,y,grid ? QColor(28,42,60) : ((x/32+y/32)%2 ? QColor(62,125,178) : QColor(240,230,200)));
        }
        result.push_back(base);
        while (result.back().width()>1) {
            const auto &last=result.back();
            QImage next(last.width()/2,last.height()/2,QImage::Format_RGB32);
            for(int y=0;y<next.height();++y) for(int x=0;x<next.width();++x) {
                QVector3D sum;
                for(int j=0;j<2;++j) for(int i=0;i<2;++i) sum+=rgb(last.pixelColor(x*2+i,y*2+j));
                next.setPixelColor(x,y,color(sum*.25f));
            }
            result.push_back(next);
        }
        return result;
    }();
    return levels;
}
int wrap(int index,int size) { return (index%size+size)%size; }
QVector3D sampleLevel(const QVector2D &uv,int level,bool bilinear) {
    const QImage &image=texturePyramid()[level];
    const float x=(uv.x()-std::floor(uv.x()))*image.width()-.5f;
    const float y=(uv.y()-std::floor(uv.y()))*image.height()-.5f;
    auto sample=[&](int a,int b){return rgb(image.pixelColor(wrap(a,image.width()),wrap(b,image.height())));};
    if(!bilinear) return sample(int(std::floor(x+.5f)),int(std::floor(y+.5f)));
    const int ix=int(std::floor(x)),iy=int(std::floor(y));
    const float fx=x-ix,fy=y-iy;
    return (sample(ix,iy)*(1-fx)+sample(ix+1,iy)*fx)*(1-fy)
         + (sample(ix,iy+1)*(1-fx)+sample(ix+1,iy+1)*fx)*fy;
}
QVector3D sampleTexture(const QVector2D &uv,float lod,Filter filter) {
    const int maximum=int(texturePyramid().size())-1;
    lod=std::clamp(lod,0.f,float(maximum));
    if(filter==Filter::Nearest) return sampleLevel(uv,0,false);
    if(filter==Filter::Bilinear) return sampleLevel(uv,0,true);
    if(filter==Filter::Mipmap) return sampleLevel(uv,int(std::floor(lod+.5f)),true);
    const int low=int(std::floor(lod)),high=std::min(low+1,maximum);
    return sampleLevel(uv,low,true)*(1-(lod-low))+sampleLevel(uv,high,true)*(lod-low);
}
float edge(const QPointF &a,const QPointF &b,const QPointF &p) {
    return float((b.x()-a.x())*(p.y()-a.y())-(b.y()-a.y())*(p.x()-a.x()));
}
void tangentFrame(const WorldTriangle &tri,QVector3D &tangent,QVector3D &bitangent) {
    const QVector3D a=tri.vertices[1].position-tri.vertices[0].position;
    const QVector3D b=tri.vertices[2].position-tri.vertices[0].position;
    const QVector2D u=tri.vertices[1].uv-tri.vertices[0].uv;
    const QVector2D v=tri.vertices[2].uv-tri.vertices[0].uv;
    const float determinant=u.x()*v.y()-u.y()*v.x();
    if(std::abs(determinant)>Epsilon) {
        tangent=(a*v.y()-b*u.y())/determinant;
        bitangent=(b*u.x()-a*v.x())/determinant;
    } else {
        const auto n=unit(cross(a,b));
        tangent=unit(cross(std::abs(n.y())<.95f?QVector3D(0,1,0):QVector3D(1,0,0),n));
        bitangent=cross(n,tangent);
    }
}

void rasterTriangle(const std::array<ClipVertex,3> &v,const WorldTriangle &material,
                    float flatIntensity,const QVector3D &faceNormal,
                    const QVector3D &sourceTangent,const QVector3D &sourceBitangent,
                    const Settings &settings,const Shader &shader,Result &result) {
    std::array<QPointF,3> p;
    std::array<float,3> q;
    for(int i=0;i<3;++i) {
        if(v[i].camera.z()<=Epsilon) return;
        p[i]=project(v[i].camera,settings);
        q[i]=settings.orthographic?1.f:1.f/v[i].camera.z();
    }
    const float area=edge(p[0],p[1],p[2]);
    if(std::abs(area)<Epsilon || !std::isfinite(area)) return;
    // Clamp before conversion: disabling side clipping must never overflow an integer.
    const double minX=std::max(0.,std::min({p[0].x(),p[1].x(),p[2].x()}));
    const double maxX=std::min(double(settings.width-1),std::max({p[0].x(),p[1].x(),p[2].x()}));
    const double minY=std::max(0.,std::min({p[0].y(),p[1].y(),p[2].y()}));
    const double maxY=std::min(double(settings.height-1),std::max({p[0].y(),p[1].y(),p[2].y()}));
    if(maxX<minX || maxY<minY) return;
    const int x0=int(std::floor(minX)), x1=int(std::ceil(maxX));
    const int y0=int(std::floor(minY)), y1=int(std::ceil(maxY));
    ++result.statistics.rasterizedTriangles;
    const float dx[3]={float(p[1].y()-p[2].y())/area,float(p[2].y()-p[0].y())/area,float(p[0].y()-p[1].y())/area};
    const float dy[3]={float(p[2].x()-p[1].x())/area,float(p[0].x()-p[2].x())/area,float(p[1].x()-p[0].x())/area};
    QVector2D ux,uy;
    float qx=0,qy=0;
    for(int i=0;i<3;++i) {
        const float weight=settings.perspectiveCorrect?q[i]:1.f;
        ux+=v[i].uv*(dx[i]*weight); uy+=v[i].uv*(dy[i]*weight);
        qx+=dx[i]*weight; qy+=dy[i]*weight;
    }
    const float edgeLength[3]={float(QVector2D(p[2]-p[1]).length()),float(QVector2D(p[0]-p[2]).length()),float(QVector2D(p[1]-p[0]).length())};
    const bool textured=material.textured || settings.shading==Shading::Texture;
    for(int y=y0;y<=y1;++y) {
        auto *row=reinterpret_cast<QRgb *>(result.image.scanLine(y));
        for(int x=x0;x<=x1;++x) {
            const QPointF center(x+.5,y+.5);
            const float b[3]={edge(p[1],p[2],center)/area,edge(p[2],p[0],center)/area,edge(p[0],p[1],center)/area};
            if(b[0]<-1e-6f || b[1]<-1e-6f || b[2]<-1e-6f) continue;
            if(settings.shading==Shading::Wireframe &&
               std::min({b[0]*std::abs(area)/edgeLength[0],b[1]*std::abs(area)/edgeLength[1],b[2]*std::abs(area)/edgeLength[2]})>.85f) continue;
            float invZ=0,denominator=0;
            for(int i=0;i<3;++i) { invZ+=b[i]*(settings.orthographic?v[i].camera.z():q[i]); denominator+=b[i]*q[i]; }
            if(settings.orthographic) invZ=1.f/invZ;
            if(invZ<=0 || !std::isfinite(invZ)) continue;
            const auto index=size_t(y)*settings.width+x;
            if(settings.depthTest && invZ<=result.inverseDepth[index]) {++result.statistics.depthRejected;continue;}
            // Camera-space Z is perspective-correct independently of the UV teaching switch.
            // World positions/normals likewise remain physically correct when affine UV is selected.
            QVector3D world,normal;
            QVector2D uv,uvNumerator;
            float intensity=0,uvDenominator=settings.perspectiveCorrect?denominator:1.f;
            for(int i=0;i<3;++i) {
                const float perspectiveWeight=b[i]*q[i]/denominator;
                world+=v[i].world*perspectiveWeight; normal+=v[i].normal*perspectiveWeight;
                intensity+=v[i].intensity*perspectiveWeight;
                uvNumerator+=v[i].uv*(b[i]*(settings.perspectiveCorrect?q[i]:1.f));
            }
            uv=uvNumerator/uvDenominator;
            normal=unit(normal,faceNormal);
            QColor base=material.color;
            if(textured) {
                const QVector2D du=(ux*uvDenominator-uvNumerator*qx)/(uvDenominator*uvDenominator);
                const QVector2D dv=(uy*uvDenominator-uvNumerator*qy)/(uvDenominator*uvDenominator);
                const float footprint=256.f*std::max(du.length(),dv.length());
                const float lod=std::log2(std::max(footprint,1.f));
                base=color(rgb(material.color)*sampleTexture(uv,lod,settings.filter));
            }
            const auto view=unit(settings.camera.position-world,{0,0,-1});
            QColor output;
            if(shader) {
                auto tangent=unit(sourceTangent-normal*dot(sourceTangent,normal));
                if(std::abs(dot(tangent,normal))>.01f) tangent=unit(cross(std::abs(normal.y())<.95f?QVector3D(0,1,0):QVector3D(1,0,0),normal));
                const float hand=dot(cross(normal,tangent),sourceBitangent)<0?-1.f:1.f;
                Fragment fragment;
                fragment.worldPosition=world;fragment.worldNormal=normal;fragment.viewDirection=view;
                fragment.worldTangent=tangent;fragment.worldBitangent=cross(normal,tangent)*hand;
                fragment.uv=uv;fragment.baseColor=base;fragment.objectId=material.objectId;fragment.x=x;fragment.y=y;
                output=shader(fragment);
            } else if(settings.shading==Shading::Depth) {
                const float distance=1.f/invZ;
                const float brightness=1.f-std::clamp((distance-settings.nearPlane)/(settings.farPlane-settings.nearPlane),0.f,1.f);
                output=QColor::fromRgbF(brightness,brightness,brightness);
            } else if(settings.shading==Shading::Wireframe) output=base;
            else if(settings.shading==Shading::Flat) output=scaleColor(base,flatIntensity);
            else if(settings.shading==Shading::Gouraud) output=scaleColor(base,intensity);
            else output=scaleColor(base,lighting(world,normal,view,settings.lightPosition));
            row[x]=output.rgb();result.inverseDepth[index]=invZ;result.objectIds[index]=material.objectId;
            ++result.statistics.shadedPixels;
        }
    }
}
} // namespace

QVector3D toCamera(const QVector3D &point,const Camera &camera) {
    const auto basis=cameraBasis(camera);const auto d=point-camera.position;
    return {dot(d,basis.right),dot(d,basis.up),dot(d,basis.forward)};
}
QPointF project(const QVector3D &point,const Settings &settings) {
    const float aspect=float(settings.width)/std::max(settings.height,1);
    const float pd=std::max(settings.projectionDistance,.01f);
    const float z=std::abs(point.z())>Epsilon?point.z():Epsilon;
    const float height=std::max(settings.orthoSize,.01f);
    const float nx=settings.orthographic?2*point.x()/(height*aspect):point.x()*pd/(z*aspect);
    const float ny=settings.orthographic?2*point.y()/height:point.y()*pd/z;
    return {(nx*.5f+.5f)*settings.width,(.5f-ny*.5f)*settings.height};
}
std::vector<Vertex> clipPolygon(const std::vector<Vertex> &polygon,const QVector3D &normal,float d) {
    std::vector<Vertex> result;if(polygon.empty())return result;
    auto previous=polygon.back();float previousDistance=dot(previous.position,normal)+d;
    for(const auto &current:polygon) {
        const float distance=dot(current.position,normal)+d;
        if((distance>=0)!=(previousDistance>=0))result.push_back(mixVertex(previous,current,previousDistance/(previousDistance-distance)));
        if(distance>=0)result.push_back(current);
        previous=current;previousDistance=distance;
    }
    return result;
}
std::vector<WorldTriangle> flatten(const Scene &scene) {
    std::vector<WorldTriangle> triangles;
    for(const auto &instance:scene.instances) {
        if(instance.model<0 || instance.model>=int(scene.models.size()) || std::abs(instance.scale)<Epsilon)continue;
        QMatrix4x4 transform;
        // Column vectors: local scale, X/Y/Z rotations, then world translation.
        transform.translate(instance.position);transform.rotate(instance.rotation.z(),0,0,1);
        transform.rotate(instance.rotation.y(),0,1,0);transform.rotate(instance.rotation.x(),1,0,0);
        transform.scale(instance.scale);
        const auto normalMatrix=transform.normalMatrix();
        const auto &mesh=scene.models[instance.model];
        for(auto face:mesh.faces) {
            if(face[0]<0||face[1]<0||face[2]<0||face[0]>=int(mesh.vertices.size())||face[1]>=int(mesh.vertices.size())||face[2]>=int(mesh.vertices.size()))continue;
            if(instance.scale<0)std::swap(face[1],face[2]);
            WorldTriangle tri;tri.color=instance.color;tri.textured=instance.textured;tri.objectId=instance.objectId;
            for(int i=0;i<3;++i) {
                const auto &vertex=mesh.vertices[face[i]];
                const QVector3D n(normalMatrix(0,0)*vertex.normal.x()+normalMatrix(0,1)*vertex.normal.y()+normalMatrix(0,2)*vertex.normal.z(),
                                  normalMatrix(1,0)*vertex.normal.x()+normalMatrix(1,1)*vertex.normal.y()+normalMatrix(1,2)*vertex.normal.z(),
                                  normalMatrix(2,0)*vertex.normal.x()+normalMatrix(2,1)*vertex.normal.y()+normalMatrix(2,2)*vertex.normal.z());
                tri.vertices[i]={transform.map(vertex.position),unit(n),vertex.uv};
            }
            triangles.push_back(tri);
        }
    }
    return triangles;
}
Mesh cube() {
    Mesh mesh;
    auto face=[&](QVector3D center,QVector3D u,QVector3D v,QVector3D normal) {
        const int start=int(mesh.vertices.size());
        mesh.vertices.push_back({center-u-v,normal,{0,0}});mesh.vertices.push_back({center+u-v,normal,{1,0}});
        mesh.vertices.push_back({center+u+v,normal,{1,1}});mesh.vertices.push_back({center-u+v,normal,{0,1}});
        mesh.faces.push_back({start,start+1,start+2});mesh.faces.push_back({start,start+2,start+3});
    };
    face({0,0,-1},{1,0,0},{0,-1,0},{0,0,-1});
    face({0,0,1},{1,0,0},{0,1,0},{0,0,1});
    face({-1,0,0},{0,0,1},{0,1,0},{-1,0,0});
    face({1,0,0},{0,0,-1},{0,1,0},{1,0,0});
    face({0,-1,0},{1,0,0},{0,0,1},{0,-1,0});
    face({0,1,0},{1,0,0},{0,0,-1},{0,1,0});
    return mesh;
}
Mesh sphere(int longitude,int latitude) {
    longitude=std::clamp(longitude,3,256);latitude=std::clamp(latitude,2,128);
    Mesh mesh;
    for(int y=0;y<=latitude;++y)for(int x=0;x<=longitude;++x) {
        const float theta=Pi*y/latitude,phi=2*Pi*x/longitude;
        const QVector3D n(std::sin(theta)*std::cos(phi),std::cos(theta),std::sin(theta)*std::sin(phi));
        mesh.vertices.push_back({n,n,{float(x)/longitude,float(y)/latitude}});
    }
    for(int y=0;y<latitude;++y)for(int x=0;x<longitude;++x) {
        const int a=y*(longitude+1)+x,d=a+1,b=a+longitude+1,c=b+1;
        if(y>0)mesh.faces.push_back({a,d,b});
        if(y<latitude-1)mesh.faces.push_back({d,c,b});
    }
    return mesh;
}
Mesh plane() {
    Mesh mesh;
    mesh.vertices={{{-1,0,-1},{0,1,0},{0,0}},{{-1,0,1},{0,1,0},{0,1}},
                   {{1,0,1},{0,1,0},{1,1}},{{1,0,-1},{0,1,0},{1,0}}};
    mesh.faces={{0,1,2},{0,2,3}};return mesh;
}
Scene demoScene(int preset,float angle) {
    Scene scene;scene.models={cube(),sphere(),plane()};
    auto add=[&](int model,QVector3D position,QVector3D rotation,float scale,QColor color,bool texture,int id) {
        scene.instances.push_back({model,position,rotation,scale,color,texture,id});
    };
    // Ground deliberately remains ID 0: the chapter-15 experiments identify receivers.
    auto ground=plane();for(auto &v:ground.vertices)v.uv*=10;scene.models.push_back(ground);
    add(3,{0,-1.2f,9},{},12,QColor(228,233,240),preset==3,0);
    if(preset==1) {
        // Interpenetrating slanted plates: no object-level painter ordering can solve this.
        auto plate=cube();for(auto &v:plate.vertices)v.position.setZ(v.position.z()*.05f);scene.models.push_back(plate);
        add(4,{-.45f,0,3},{0,48+angle,0},1.6f,QColor(225,95,80),false,1);
        add(4,{.45f,.15f,3},{0,-48+angle,0},1.6f,QColor(70,156,211),false,2);
        add(1,{0,-.45f,5},{0,angle,0},.7f,QColor(240,189,67),false,3);
    } else if(preset==2) {
        // A triangle/box close enough to straddle the movable near plane at 0.35...10.
        add(0,{-.45f,.0f,.2f},{15,30+angle,8},.65f,QColor(234,117,64),false,1);
        add(0,{1,-.3f,2},{15,angle,0},.9f,QColor(78,157,207),false,2);
        add(1,{-1.4f,-.25f,4},{},.9f,QColor(124,186,112),false,3);
    } else if(preset==3) {
        add(0,{-1.7f,-.25f,3},{0,25+angle,0},.95f,QColor(245,245,245),true,1);
        add(0,{1.2f,-.4f,6},{0,-20+angle,0},.8f,QColor(255,225,188),true,2);
        add(0,{-.4f,-.5f,10},{0,angle,0},.7f,QColor(214,244,222),true,3);
    } else {
        add(0,{-1.65f,-.25f,3},{15,30+angle,0},.95f,QColor(76,147,218),false,1);
        add(0,{1.65f,-.55f,4.5f},{0,-25+angle,8},.65f,QColor(236,152,64),false,2);
        add(1,{.1f,-.2f,2},{0,angle,0},1,QColor(215,91,116),false,3);
        add(1,{.2f,-.55f,6},{0,angle,0},.65f,QColor(110,182,128),false,4);
    }
    return scene;
}
float lighting(const QVector3D &point,const QVector3D &normal,const QVector3D &view,
               const QVector3D &lightPosition,float specular) {
    const auto n=unit(normal), l=unit(lightPosition-point), v=unit(view,{0,0,-1});
    const float diffuse=std::max(0.f,dot(n,l));
    const auto reflection=n*(2*dot(n,l))-l;
    const float highlight=diffuse>0 && specular>=0 ? std::pow(std::max(0.f,dot(unit(reflection),v)),specular):0;
    return .18f+.72f*diffuse+.48f*highlight;
}
QColor scaleColor(const QColor &base,float intensity) {return color(rgb(base)*std::max(intensity,0.f));}
QImage depthImage(const Result &result) {
    QImage image(result.image.size(),QImage::Format_RGB32);image.fill(QColor(22,29,40));
    float nearZ=std::numeric_limits<float>::max(),farZ=0;
    for(const float inverse:result.inverseDepth)if(inverse>0) {nearZ=std::min(nearZ,1/inverse);farZ=std::max(farZ,1/inverse);}
    for(int y=0;y<image.height();++y)for(int x=0;x<image.width();++x) {
        const size_t index=size_t(y)*image.width()+x;
        if(index<result.inverseDepth.size() && result.inverseDepth[index]>0) {
            const float value=1-(1/result.inverseDepth[index]-nearZ)/std::max(farZ-nearZ,.001f);
            const int grey=std::clamp(int(value*215+35),0,255);image.setPixel(x,y,qRgb(grey,grey,grey));
        }
    }
    return image;
}
Result render(const Scene &scene,const Settings &settings,const Shader &shader) {
    Result result;
    if(settings.width<=0||settings.height<=0)return result;
    result.image=QImage(settings.width,settings.height,QImage::Format_RGB32);result.image.fill(settings.background);
    const size_t count=size_t(settings.width)*settings.height;
    result.inverseDepth.assign(count,0);result.objectIds.assign(count,-1);
    const float near=std::max(settings.nearPlane,.001f),far=std::max(settings.farPlane,near+.001f);
    const float aspect=float(settings.width)/settings.height,pd=std::max(settings.projectionDistance,.01f);
    const float halfHeight=std::max(settings.orthoSize,.01f)*.5f,halfWidth=halfHeight*aspect;
    for(const auto &tri:flatten(scene)) {
        ++result.statistics.inputTriangles;
        const auto normal=unit(cross(tri.vertices[1].position-tri.vertices[0].position,tri.vertices[2].position-tri.vertices[0].position));
        const auto center=(tri.vertices[0].position+tri.vertices[1].position+tri.vertices[2].position)/3;
        const auto towardCamera=settings.orthographic? -cameraBasis(settings.camera).forward : settings.camera.position-center;
        if(settings.culling && dot(normal,towardCamera)<=0)continue;
        if(cross(tri.vertices[1].position-tri.vertices[0].position,tri.vertices[2].position-tri.vertices[0].position).lengthSquared()<Epsilon*Epsilon)continue;
        const float flatIntensity=lighting(center,normal,settings.camera.position-center,settings.lightPosition);
        std::vector<ClipVertex> polygon;
        for(const auto &vertex:tri.vertices)polygon.push_back({toCamera(vertex.position,settings.camera),vertex.position,vertex.normal,vertex.uv,
            lighting(vertex.position,vertex.normal,settings.camera.position-vertex.position,settings.lightPosition)});
        if(settings.clipping) {
            polygon=clipAttributes(polygon,{0,0,1},-near);polygon=clipAttributes(polygon,{0,0,-1},far);
            if(settings.orthographic) {
                polygon=clipAttributes(polygon,{1,0,0},halfWidth);polygon=clipAttributes(polygon,{-1,0,0},halfWidth);
                polygon=clipAttributes(polygon,{0,1,0},halfHeight);polygon=clipAttributes(polygon,{0,-1,0},halfHeight);
            } else {
                polygon=clipAttributes(polygon,{1,0,aspect/pd},0);polygon=clipAttributes(polygon,{-1,0,aspect/pd},0);
                polygon=clipAttributes(polygon,{0,1,1/pd},0);polygon=clipAttributes(polygon,{0,-1,1/pd},0);
            }
        }
        QVector3D tangent,bitangent;tangentFrame(tri,tangent,bitangent);
        for(size_t i=1;i+1<polygon.size();++i) {
            ++result.statistics.clippedTriangles;
            rasterTriangle({polygon[0],polygon[i],polygon[i+1]},tri,flatIntensity,normal,tangent,bitangent,settings,shader,result);
        }
    }
    return result;
}
} // namespace Soft3D
