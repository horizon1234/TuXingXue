#include "effects.h"
#include <QGuiApplication>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {
void require(bool pass,const char *message) {if(!pass) throw std::runtime_error(message);}
int changed(const QImage &a,const QImage &b) {
    require(a.size()==b.size(),"image size mismatch");int count=0;
    for(int y=0;y<a.height();++y) for(int x=0;x<a.width();++x)
        if(a.pixel(x,y)!=b.pixel(x,y)) ++count;
    return count;
}
Soft3D::Scene testScene() {
    Soft3D::Scene scene;
    scene.models={Soft3D::plane(),Soft3D::cube(),Soft3D::sphere(20,12)};
    Soft3D::Instance floor;
    floor.model=0;floor.position={0,0,4};floor.scale=6;floor.color=QColor(205,214,225);floor.objectId=0;
    Soft3D::Instance cube;
    cube.model=1;cube.position={0,1,4};cube.scale=1;cube.color=QColor(190,120,65);cube.objectId=1;
    scene.instances={floor,cube};return scene;
}
Soft3D::Settings cameraSettings() {
    Soft3D::Settings s;
    s.width=192;s.height=192;
    s.camera={{6,5,-7},{0,.6f,4}};s.lightPosition={-3,7,1};
    return s;
}
bool rayBox(QVector3D p,QVector3D light,float margin) {
    const QVector3D lo(-1-margin,0-margin,3-margin),hi(1+margin,2+margin,5+margin);
    const QVector3D d=light-p;
    float t0=.0001f,t1=.9999f;
    for(int a=0;a<3;++a) {
        if(std::abs(d[a])<1e-8f) {if(p[a]<lo[a]||p[a]>hi[a]) return false;continue;}
        float near=(lo[a]-p[a])/d[a],far=(hi[a]-p[a])/d[a];
        if(near>far) std::swap(near,far);
        t0=std::max(t0,near);t1=std::min(t1,far);
        if(t0>t1) return false;
    }
    return true;
}
bool rayTriangles(QVector3D point,QVector3D light,const std::vector<Soft3D::WorldTriangle> &triangles) {
    const auto direction=light-point;
    for(const auto &triangle:triangles) {
        if(triangle.objectId==0) continue;
        const auto a=triangle.vertices[0].position;
        const auto e1=triangle.vertices[1].position-a,e2=triangle.vertices[2].position-a;
        const auto h=QVector3D::crossProduct(direction,e2);
        const float det=QVector3D::dotProduct(e1,h);
        if(std::abs(det)<1e-9f) continue;
        const auto s=point-a;
        const float u=QVector3D::dotProduct(s,h)/det;
        if(u<0||u>1) continue;
        const auto q=QVector3D::crossProduct(s,e1);
        const float v=QVector3D::dotProduct(direction,q)/det;
        if(v<0||u+v>1) continue;
        const float t=QVector3D::dotProduct(e2,q)/det;
        if(t>.0001f && t<.9999f) return true;
    }
    return false;
}
void defaultSceneStencilOracle(int resolution) {
    auto scene=Soft3D::demoScene(0);
    for(auto &instance:scene.instances) if(instance.objectId>0) instance.rotation.setY(instance.rotation.y()+20);
    auto s=cameraSettings();
    s.width=s.height=resolution;
    const float elevation=10*3.14159265358979323846f/180;
    s.camera={{0,std::sin(elevation)*9,3-std::cos(elevation)*9},{0,0,3}};
    s.lightPosition={-3,6,-2};
    std::vector<QVector3D> world(size_t(s.width)*s.height);
    const auto gbuffer=Soft3D::render(scene,s,[&](const Soft3D::Fragment &f){
        world[size_t(f.y)*s.width+f.x]=f.worldPosition;return f.baseColor;
    });
    Effects::Settings e;e.mode=Effects::StencilShadows;
    const auto result=Effects::render(scene,s,e);
    const auto triangles=Soft3D::flatten(scene);
    int checked=0,mismatch=0,objectChecked=0,objectMismatch=0,expected=0,actual=0;
    for(int y=0;y<s.height;++y) for(int x=0;x<s.width;++x) {
        const size_t i=size_t(y)*s.width+x;
        if(gbuffer.inverseDepth[i]<=0) continue;
        const bool truth=rayTriangles(world[i],s.lightPosition,triangles);
        const bool mask=result.diagnostic.pixelColor(x,y).red()>100;
        ++checked;expected+=truth;actual+=mask;mismatch+=(truth!=mask);
        if(gbuffer.objectIds[i]>0) {++objectChecked;objectMismatch+=(truth!=mask);}
    }
    std::cout<<"default-scene "<<resolution<<"px all-surface stencil oracle: checked="<<checked<<", expected="<<expected
        <<", actual="<<actual<<", mismatch="<<mismatch<<", object mismatch="<<objectMismatch<<'/'<<objectChecked<<'\n';
    require(objectChecked>200,"default oracle must inspect visible caster surfaces");
    require(objectMismatch<std::max(5,objectChecked/100),"light-facing caster surfaces must not self-shadow at coincident near caps");
    require(mismatch<std::max(10,checked/200),"default stencil differs from independent triangle-ray oracle");
}
void stencilOracle(const Soft3D::Scene &scene,Soft3D::Settings s) {
    std::vector<QVector3D> world(size_t(s.width)*s.height);
    auto gbuffer=Soft3D::render(scene,s,[&](const Soft3D::Fragment &f){
        world[size_t(f.y)*s.width+f.x]=f.worldPosition;return f.baseColor;
    });
    Effects::Settings effects;effects.mode=Effects::StencilShadows;
    const auto result=Effects::render(scene,s,effects);
    const auto ambient=Soft3D::scaleColor(scene.instances[0].color,.18f);
    int checked=0,mismatch=0,expectedShadows=0,actualShadows=0;
    for(int y=0;y<s.height;++y) for(int x=0;x<s.width;++x) {
        const size_t i=size_t(y)*s.width+x;
        if(gbuffer.inverseDepth[i]<=0 || gbuffer.objectIds[i]!=0) continue;
        const auto p=world[i];
        const bool expanded=rayBox(p,s.lightPosition,.025f),contracted=rayBox(p,s.lightPosition,-.025f);
        if(expanded!=contracted) continue; // A pixel on the analytic silhouette is ambiguous.
        const bool shadow=result.diagnostic.pixelColor(x,y).red()>100;
        if(shadow) require(result.frame.image.pixel(x,y)==ambient.rgb(),"stencil shadows must preserve the material ambient term");
        ++checked;expectedShadows+=contracted;actualShadows+=shadow;mismatch+=(shadow!=contracted);
    }
    std::cout<<"z-fail oracle: checked="<<checked<<", expected="<<expectedShadows
             <<", actual="<<actualShadows<<", mismatch="<<mismatch<<'\n';
    require(checked>1000,"not enough receiving ground samples for stencil oracle");
    require(expectedShadows>20,"oracle scene must cast visible shadows");
    require(mismatch<std::max(8,checked/100),"z-fail stencil mask differs from independent ray/AABB oracle");
}
void shadowMapOracle(const Soft3D::Scene &scene,const Soft3D::Settings &s) {
    std::vector<QVector3D> world(size_t(s.width)*s.height);
    const auto gbuffer=Soft3D::render(scene,s,[&](const Soft3D::Fragment &f){
        world[size_t(f.y)*s.width+f.x]=f.worldPosition;return f.baseColor;
    });
    Effects::Settings e;e.mode=Effects::ShadowMapping;e.pcf=false;e.bias=.025f;
    const auto enabled=Effects::render(scene,s,e);e.enabled=false;
    const auto disabled=Effects::render(scene,s,e);
    // Bounding box center of this particular scene is (0,1,4). The shadow map
    // uses a directional light aimed at that center, unlike the point-light volume.
    const auto towardLight=(s.lightPosition-QVector3D(0,1,4)).normalized();
    int checked=0,mismatch=0,expectedShadows=0;
    for(int y=0;y<s.height;++y) for(int x=0;x<s.width;++x) {
        const size_t i=size_t(y)*s.width+x;
        if(gbuffer.inverseDepth[i]<=0 || gbuffer.objectIds[i]!=0) continue;
        auto p=world[i];
        const bool expanded=rayBox(p,p+towardLight*100,.05f),contracted=rayBox(p,p+towardLight*100,-.05f);
        if(expanded!=contracted) continue;
        const bool shadow=enabled.frame.image.pixel(x,y)!=disabled.frame.image.pixel(x,y);
        ++checked;expectedShadows+=contracted;mismatch+=(shadow!=contracted);
    }
    std::cout<<"shadow map oracle: checked="<<checked<<", expected="<<expectedShadows<<", mismatch="<<mismatch<<'\n';
    require(expectedShadows>10,"directional oracle must include visible receiving shadows");
    require(mismatch<std::max(8,checked/100),"shadow map has excessive acne or missing receiving shadows");
}
}
int main(int argc,char **argv) {
    qputenv("QT_QPA_PLATFORM","offscreen");
    QGuiApplication app(argc,argv);
    try {
        const auto scene=testScene();auto s=cameraSettings();
        const auto n=Effects::normalMapVector({.13f,.27f},2);
        require(std::abs(n.length()-1)<1e-5f,"normal map samples must be normalized");
        const auto world=Effects::tangentToWorld({0,0,1},{0,1,0},{1,0,0},{0,0,-1});
        require((world-QVector3D(0,1,0)).length()<1e-5f,"flat tangent normal must equal surface normal");
        const auto tilted=Effects::tangentToWorld({1,0,0},{0,1,0},{1,0,0},{0,0,-1});
        require((tilted-QVector3D(1,0,0)).length()<1e-5f,"TBN tangent axis direction mismatch");
        const auto reflected=Effects::reflectedDirection(QVector3D(1,-1,0).normalized(),{0,1,0});
        require((reflected-QVector3D(1,1,0).normalized()).length()<1e-5f,"reflection invariant failed");
        const QVector3D directions[]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
        for(int f=0;f<6;++f) {
            const auto c=Effects::cubeCoordinate(directions[f]);
            require(c.face==f && (c.uv-QVector2D(.5f,.5f)).length()<1e-5f,"cubemap cardinal face lookup incorrect");
        }
        const auto edge=Effects::cubeCoordinate({1,0,-1});
        require(edge.face==0 && std::abs(edge.uv.x()-1)<1e-5f,"cubemap orientation incorrect");
        Effects::Settings e;e.enabled=false;
        auto baseline=Effects::render(scene,s,e);
        for(int mode=0;mode<4;++mode) {
            e.mode=mode;e.enabled=false;
            auto disabled=Effects::render(scene,s,e);
            if(mode!=Effects::ShadowMapping)
                require(changed(baseline.frame.image,disabled.frame.image)==0,"point-light effects must share unchanged baseline");
            e.enabled=true;
            auto enabled=Effects::render(scene,s,e);
            const int count=changed(disabled.frame.image,enabled.frame.image);
            std::cout<<"mode "<<mode<<": changed "<<count<<" pixels; shadows "<<enabled.shadowPixels<<'\n';
            require(count>30,"effect must visibly alter scene");
            require(!enabled.diagnostic.isNull(),"effect must expose intermediate diagnostic image");
            if(mode>=2) require(enabled.shadowPixels>20,"shadow algorithms must cast visible shadows");
        }
        e.mode=Effects::NormalMapping;e.enabled=true;e.strength=0;
        require(changed(Effects::render(scene,s,e).frame.image,baseline.frame.image)==0,"zero bump strength must restore baseline");
        e.mode=Effects::ShadowMapping;e.pcf=false;e.bias=.03f;
        auto hard=Effects::render(scene,s,e);
        e.pcf=true;auto filtered=Effects::render(scene,s,e);
        require(changed(hard.frame.image,filtered.frame.image)>5,"3x3 PCF must alter shadow edges");
        e.bias=100;
        auto biased=Effects::render(scene,s,e);
        require(biased.shadowPixels==0,"large world-depth bias must remove shadow comparisons");
        defaultSceneStencilOracle(192);
        defaultSceneStencilOracle(360);
        stencilOracle(scene,s);
        shadowMapOracle(scene,s);
        // Move the near plane through volume geometry and move the eye close to the shadow.
        s.camera={{4,2,0},{0,0,4}};s.nearPlane=2.8f;
        stencilOracle(scene,s);
        std::cout<<"All Chapter 15 effects checks passed.\n";
        return 0;
    } catch(const std::exception &error) {
        std::cerr<<"FAIL: "<<error.what()<<'\n';return 1;
    }
}
