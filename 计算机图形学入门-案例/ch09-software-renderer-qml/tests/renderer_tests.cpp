#include "softwarerenderer.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

using namespace Soft3D;
namespace {
int checks=0;
void require(bool condition,const char *message) {++checks;if(!condition)throw std::runtime_error(message);}
bool close(float a,float b,float epsilon=1e-4f){return std::abs(a-b)<epsilon;}
bool close(const QVector3D &a,const QVector3D &b,float epsilon=1e-4f){return(a-b).length()<epsilon;}
Mesh triangle(float z=3) {
    return {{{{-1,-1,z},{0,0,-1},{0,0}},{{0,1,z},{0,0,-1},{.5f,1}},{{1,-1,z},{0,0,-1},{1,0}}},{{0,1,2}}};
}
Scene sceneWith(const Mesh &mesh,QColor base=Qt::white) {
    Scene scene;scene.models.push_back(mesh);scene.instances.push_back({0,{},{},1,base,false,1});return scene;
}
Settings settings() {
    Settings s;s.width=160;s.height=120;s.camera={{0,0,0},{0,0,1}};
    s.projectionDistance=1.3f;s.shading=Shading::Phong;s.culling=true;return s;
}
auto materialShader=[](const Fragment &fragment){return fragment.baseColor;};
int difference(const QImage &a,const QImage &b) {
    int count=0;for(int y=0;y<a.height();++y)for(int x=0;x<a.width();++x)count+=a.pixel(x,y)!=b.pixel(x,y);return count;
}
void projectionAndTransform() {
    auto s=settings();s.width=640;s.height=320;s.projectionDistance=2;
    const auto a=project({1,0,2},s),b=project({1,0,4},s);
    require(close(float(a.x()-320),2*float(b.x()-320)),"perspective halves offsets when distance doubles");
    require(close(float(project({0,1,2},s).y()),0),"positive camera Y projects upward");
    s.orthographic=true;require(project({1,2,2},s)==project({1,2,20},s),"orthographic projection independent of Z");
    require(close(toCamera({3,2,4},{{1,2,3},{1,2,4}}),{2,0,1}),"camera translation and +Z basis");
    require(close(toCamera({0,0,3},{{0,0,0},{1,0,0}}),{-3,0,0}),"right is worldUp cross forward");
    Scene scene=sceneWith(triangle());scene.models[0].vertices[0].position={1,0,0};scene.models[0].vertices[0].normal={1,0,0};
    scene.instances[0].position={3,4,5};scene.instances[0].rotation={0,0,90};scene.instances[0].scale=2;
    const auto flattened=flatten(scene);
    require(close(flattened[0].vertices[0].position,{3,6,5}),"transform order is T*Rz*Ry*Rx*S");
    require(close(flattened[0].vertices[0].normal,{0,1,0}),"normal transformed and normalized");
    scene=sceneWith(cube());scene.instances[0].scale=-2;
    for(const auto &tri:flatten(scene)) {
        const auto n=QVector3D::crossProduct(tri.vertices[1].position-tri.vertices[0].position,tri.vertices[2].position-tri.vertices[0].position);
        require(QVector3D::dotProduct(n,tri.vertices[0].normal)>0,"negative uniform scale keeps winding outward");
    }
    const auto roundMesh=sphere(12,8);
    for(const auto &face:roundMesh.faces) {
        const auto a=roundMesh.vertices[face[0]].position,b=roundMesh.vertices[face[1]].position,c=roundMesh.vertices[face[2]].position;
        require(QVector3D::dotProduct(QVector3D::crossProduct(b-a,c-a),a+b+c)>0,"sphere face winding points outward");
    }
}
void clipping() {
    const std::vector<Vertex> input={{{-1,0,2},{1,0,0},{0,0}},{{1,0,2},{0,1,0},{1,0}},{{1,2,2},{0,0,1},{1,1}}};
    const auto output=clipPolygon(input,{1,0,0},0);
    require(output.size()==4,"one outside vertex clips triangle into quad");
    int intersections=0;
    for(const auto &vertex:output) {
        require(vertex.position.x()>=0,"all clipped vertices inside");
        if(close(vertex.position.x(),0)) {
            ++intersections;require(close(vertex.uv.x(),.5f),"intersection UV uses exact edge fraction");
            require(close(vertex.normal.x(),.5f),"normal interpolated at intersection before normalization");
        }
    }
    require(intersections==2,"exactly two plane intersections");
    require(clipPolygon(input,{0,0,1},-3).empty(),"fully outside triangle rejected");
    require(clipPolygon(input,{0,0,1},-1).size()==3,"fully inside unchanged");
    std::vector<Vertex> twoOutside=input;twoOutside[2].position.setX(-1);
    require(clipPolygon(twoOutside,{1,0,0},0).size()==3,"two outside vertices yield one triangle");
    require(clipPolygon({}, {1,0,0},0).empty(),"empty polygon safe");
    auto s=settings();s.nearPlane=2.5f;s.culling=false;
    auto crossing=triangle(3);crossing.vertices[0].position.setZ(1);
    const auto rendered=render(sceneWith(crossing),s,materialShader);
    require(rendered.statistics.clippedTriangles==2,"render near clipping triangulates quad");
    for(float inverse:rendered.inverseDepth)require(inverse<=1.f/2.5f+1e-5f,"near-plane depth respected");
}
void depthAndCulling() {
    auto s=settings();Scene scene;scene.models={triangle(2),triangle(4)};
    scene.instances={{0,{},{},1,QColor(245,70,60),false,1},{1,{},{},1,QColor(40,90,235),false,2}};
    const auto a=render(scene,s,materialShader);std::reverse(scene.instances.begin(),scene.instances.end());
    const auto b=render(scene,s,materialShader);
    require(a.image==b.image,"z buffer independent of triangle submission order");
    const size_t center=size_t(s.height/2)*s.width+s.width/2;
    require(a.objectIds[center]==1 && close(a.inverseDepth[center],.5f),"nearest surface ID and inverse Z stored");
    s.depthTest=false;const auto c=render(scene,s,materialShader);std::reverse(scene.instances.begin(),scene.instances.end());
    const auto d=render(scene,s,materialShader);require(c.image!=d.image,"disabling z buffer exhibits painter order failure");
    scene=sceneWith(triangle());std::swap(scene.models[0].faces[0][1],scene.models[0].faces[0][2]);s=settings();
    require(render(scene,s).statistics.shadedPixels==0,"back facing triangle culled");
    s.culling=false;require(render(scene,s).statistics.shadedPixels>0,"culling switch restores back facing triangle");
    s=settings();scene=sceneWith(cube());scene.instances[0].position={0,0,5};
    const auto culled=render(scene,s);s.culling=false;const auto unculled=render(scene,s);
    require(culled.statistics.rasterizedTriangles<unculled.statistics.rasterizedTriangles,"cube uses outward faces");
    require(culled.image==unculled.image,"backface culling does not remove visible cube surface");
}
void perspectiveAndFiltering() {
    auto s=settings();s.width=192;s.height=160;s.culling=false;
    Mesh mesh={{{{-1.2f,-1,2},{0,0,-1},{0,0}},{{-1.2f,1,7},{0,0,-1},{0,12}},{{1.2f,-1,2},{0,0,-1},{12,0}},{{1.2f,1,7},{0,0,-1},{12,12}}},{{0,1,2},{2,1,3}}};
    Scene scene=sceneWith(mesh);
    auto uvShader=[](const Fragment &f){return QColor::fromRgbF(std::clamp(f.uv.x()/12,0.f,1.f),std::clamp(f.uv.y()/12,0.f,1.f),0);};
    const auto perspective=render(scene,s,uvShader);s.perspectiveCorrect=false;const auto affine=render(scene,s,uvShader);
    require(difference(perspective.image,affine.image)>100,"perspective UV differs from affine interpolation on receding quad");
    require(perspective.inverseDepth==affine.inverseDepth,"UV teaching switch does not alter geometric depths");
    s.perspectiveCorrect=true;
    bool interpolationChecked=false;
    render(scene,s,[&](const Fragment &f){
        // The receding quad is planar: world Y=-1+UV.y/6 and Z=2+5*UV.y/12.
        // These analytic identities independently verify the rational interpolation.
        require(close(f.worldPosition.y(),-1+f.uv.y()/6,2e-4f),"perspective UV agrees with analytic world plane");
        require(close(f.worldPosition.z(),2+5*f.uv.y()/12,2e-4f),"UV interpolates the correct camera-space surface");
        interpolationChecked=true;return f.baseColor;
    });
    require(interpolationChecked,"perspective interpolation sampled");
    s.perspectiveCorrect=true;s.shading=Shading::Texture;
    s.filter=Filter::Nearest;const auto nearest=render(scene,s);
    s.filter=Filter::Bilinear;const auto bilinear=render(scene,s);
    s.filter=Filter::Mipmap;const auto mipmap=render(scene,s);
    s.filter=Filter::Trilinear;const auto trilinear=render(scene,s);
    require(difference(nearest.image,bilinear.image)>20,"nearest and bilinear sampling differ");
    require(difference(bilinear.image,mipmap.image)>100,"true derivative mip level changes minification");
    require(difference(mipmap.image,trilinear.image)>20,"trilinear blends adjacent mip levels");
    bool tangentChecked=false;
    render(scene,s,[&](const Fragment &f){
        require(close(f.worldNormal.length(),1),"fragment normal normalized");
        require(close(f.worldTangent.length(),1),"fragment tangent normalized");
        require(std::abs(QVector3D::dotProduct(f.worldNormal,f.worldTangent))<1e-4f,"TBN orthogonal");
        tangentChecked=true;return f.baseColor;
    });
    require(tangentChecked,"shader override receives visible fragments");
}
void orthographicDepthAndScenes() {
    auto s=settings();s.width=100;s.height=100;s.orthographic=true;s.orthoSize=4;s.culling=false;
    Mesh mesh={{{{-1,-1,2},{0,0,-1},{0,0}},{{-1,1,4},{0,0,-1},{0,1}},{{1,-1,6},{0,0,-1},{1,0}}},{{0,1,2}}};
    const auto result=render(sceneWith(mesh),s,materialShader);
    const int x=40,y=64;const float wx=(float(x)+.5f-50)/25,wy=(50-float(y)-.5f)/25;
    const float z=2+(wy+1)+2*(wx+1);
    require(close(result.inverseDepth[y*100+x],1/z),"orthographic stores reciprocal of linearly interpolated Z");
    for(int preset=0;preset<4;++preset) {
        s=settings();s.camera=Camera();const auto scene=demoScene(preset,20);const auto rendered=render(scene,s);
        require(rendered.statistics.shadedPixels>0,"every scene preset renders");
        require(scene.instances[0].objectId==0,"effects receiver ground ID remains zero");
        const auto depth=depthImage(rendered);require(depth.size()==rendered.image.size(),"depth preview dimensions match render");
    }
    s=settings();s.camera={{0,.348623f,-.984779f},{0,0,3}};s.nearPlane=1.2f;
    const auto scene=demoScene(2);const auto clipped=render(scene,s);s.clipping=false;const auto raw=render(scene,s);
    require(clipped.image!=raw.image,"near-plane demonstration has visible clipping change");
    s.width=0;require(render(scene,s).image.isNull(),"empty dimensions handled safely");
}
} // namespace
int main() {
    try {
        projectionAndTransform();clipping();depthAndCulling();perspectiveAndFiltering();orthographicDepthAndScenes();
        std::cout<<"Software renderer: "<<checks<<" checks passed\n";return 0;
    } catch(const std::exception &e) {std::cerr<<"FAILED: "<<e.what()<<"\n";return 1;}
}
