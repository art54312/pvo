#include "AirDefenseEngine.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace pvo {
namespace {
constexpr float PI=3.14159265f;
struct M4 { float a[16]{}; };
M4 identity(){ M4 m{}; m.a[0]=m.a[5]=m.a[10]=m.a[15]=1; return m; }
M4 mul(const M4& x,const M4& y){ M4 o{}; for(int c=0;c<4;c++)for(int r=0;r<4;r++)for(int k=0;k<4;k++)o.a[c*4+r]+=x.a[k*4+r]*y.a[c*4+k]; return o; }
M4 translate(float x,float y,float z){M4 m=identity();m.a[12]=x;m.a[13]=y;m.a[14]=z;return m;}
M4 scale(float x,float y,float z){M4 m=identity();m.a[0]=x;m.a[5]=y;m.a[10]=z;return m;}
M4 rotY(float a){M4 m=identity();m.a[0]=cosf(a);m.a[2]=-sinf(a);m.a[8]=sinf(a);m.a[10]=cosf(a);return m;}
M4 rotX(float a){M4 m=identity();m.a[5]=cosf(a);m.a[6]=sinf(a);m.a[9]=-sinf(a);m.a[10]=cosf(a);return m;}
M4 perspective(float fov,float asp,float n,float f){M4 m{};float t=1/tanf(fov*.5f);m.a[0]=t/asp;m.a[5]=t;m.a[10]=(f+n)/(n-f);m.a[11]=-1;m.a[14]=(2*f*n)/(n-f);return m;}
M4 look(Vec3 e,Vec3 c){float fx=c.x-e.x,fy=c.y-e.y,fz=c.z-e.z;float fl=sqrtf(fx*fx+fy*fy+fz*fz);fx/=fl;fy/=fl;fz/=fl;float sx=-fz,sy=0,sz=fx;float sl=sqrtf(sx*sx+sz*sz);sx/=sl;sz/=sl;float ux=sy*fz-sz*fy,uy=sz*fx-sx*fz,uz=sx*fy-sy*fx;M4 m=identity();m.a[0]=sx;m.a[4]=sy;m.a[8]=sz;m.a[1]=ux;m.a[5]=uy;m.a[9]=uz;m.a[2]=-fx;m.a[6]=-fy;m.a[10]=-fz;m.a[12]=-(sx*e.x+sy*e.y+sz*e.z);m.a[13]=-(ux*e.x+uy*e.y+uz*e.z);m.a[14]=fx*e.x+fy*e.y+fz*e.z;return m;}
GLuint compile(GLenum type,const char* src){GLuint s=glCreateShader(type);glShaderSource(s,1,&src,nullptr);glCompileShader(s);return s;}
const char* VS="#version 300 es\nlayout(location=0) in vec3 p;layout(location=1) in vec3 n;uniform mat4 uMvp;uniform mat4 uModel;out vec3 N;out vec3 W;void main(){W=(uModel*vec4(p,1.)).xyz;N=normalize(mat3(uModel)*n);gl_Position=uMvp*vec4(p,1.);}";
const char* FS="#version 300 es\nprecision mediump float;in vec3 N;in vec3 W;uniform vec3 uColor;uniform vec3 uLight;out vec4 frag;void main(){float d=max(dot(normalize(N),normalize(uLight)),0.);float shade=.36+.64*d;float haze=clamp((length(W.xz)-45.)/90.,0.,.32);vec3 c=uColor*shade;c=mix(c,vec3(.49,.57,.59),haze);frag=vec4(c,1.);}";
}
void AirDefenseEngine::surface(int w,int h){width_=std::max(1,w);height_=std::max(1,h);glViewport(0,0,width_,height_);if(!program_)initGl();}
void AirDefenseEngine::initGl(){GLuint vs=compile(GL_VERTEX_SHADER,VS),fs=compile(GL_FRAGMENT_SHADER,FS);program_=glCreateProgram();glAttachShader(program_,vs);glAttachShader(program_,fs);glLinkProgram(program_);glDeleteShader(vs);glDeleteShader(fs);mvpLoc_=glGetUniformLocation(program_,"uMvp");modelLoc_=glGetUniformLocation(program_,"uModel");colorLoc_=glGetUniformLocation(program_,"uColor");lightLoc_=glGetUniformLocation(program_,"uLight");glGenVertexArrays(1,&vao_);glGenBuffers(1,&vbo_);glBindVertexArray(vao_);glBindBuffer(GL_ARRAY_BUFFER,vbo_);
    // Indexed face normals keep hard-surface vehicle edges crisp.
    const float v[]={-0.5,-0.5,.5,0,0,1, .5,-.5,.5,0,0,1, .5,.5,.5,0,0,1, -.5,-.5,.5,0,0,1, .5,.5,.5,0,0,1, -.5,.5,.5,0,0,1,
    .5,-.5,-.5,0,0,-1, -.5,-.5,-.5,0,0,-1, -.5,.5,-.5,0,0,-1, .5,-.5,-.5,0,0,-1, -.5,.5,-.5,0,0,-1, .5,.5,-.5,0,0,-1,
    -.5,-.5,-.5,-1,0,0, -.5,-.5,.5,-1,0,0, -.5,.5,.5,-1,0,0, -.5,-.5,-.5,-1,0,0, -.5,.5,.5,-1,0,0, -.5,.5,-.5,-1,0,0,
    .5,-.5,.5,1,0,0, .5,-.5,-.5,1,0,0, .5,.5,-.5,1,0,0, .5,-.5,.5,1,0,0, .5,.5,-.5,1,0,0, .5,.5,.5,1,0,0,
    -.5,.5,.5,0,1,0, .5,.5,.5,0,1,0, .5,.5,-.5,0,1,0, -.5,.5,.5,0,1,0, .5,.5,-.5,0,1,0, -.5,.5,-.5,0,1,0,
    -.5,-.5,-.5,0,-1,0, .5,-.5,-.5,0,-1,0, .5,-.5,.5,0,-1,0, -.5,-.5,-.5,0,-1,0, .5,-.5,.5,0,-1,0, -.5,-.5,.5,0,-1,0};
    glBufferData(GL_ARRAY_BUFFER,sizeof(v),v,GL_STATIC_DRAW);glEnableVertexAttribArray(0);glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,6*sizeof(float),(void*)0);glEnableVertexAttribArray(1);glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,6*sizeof(float),(void*)(3*sizeof(float)));glBindVertexArray(0);glGenVertexArrays(1,&cylinderVao_);glGenBuffers(1,&cylinderVbo_);glBindVertexArray(cylinderVao_);glBindBuffer(GL_ARRAY_BUFFER,cylinderVbo_);glBufferData(GL_ARRAY_BUFFER,24*6*6*sizeof(float),nullptr,GL_STREAM_DRAW);glEnableVertexAttribArray(0);glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,6*sizeof(float),(void*)0);glEnableVertexAttribArray(1);glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,6*sizeof(float),(void*)(3*sizeof(float)));glBindVertexArray(0);std::vector<float> sv;const int stacks=10,slices=16;for(int iy=0;iy<stacks;iy++){float p0=-PI*.5f+PI*iy/stacks,p1=-PI*.5f+PI*(iy+1)/stacks;for(int ix=0;ix<slices;ix++){float a0=2*PI*ix/slices,a1=2*PI*(ix+1)/slices;float q[4][3]={{cosf(p0)*cosf(a0),sinf(p0),cosf(p0)*sinf(a0)},{cosf(p0)*cosf(a1),sinf(p0),cosf(p0)*sinf(a1)},{cosf(p1)*cosf(a1),sinf(p1),cosf(p1)*sinf(a1)},{cosf(p1)*cosf(a0),sinf(p1),cosf(p1)*sinf(a0)}};int order[]={0,2,1,0,3,2};for(int oi:order)for(int k=0;k<3;k++){sv.push_back(q[oi][k]);sv.push_back(q[oi][k]);}}}glGenVertexArrays(1,&sphereVao_);glGenBuffers(1,&sphereVbo_);glBindVertexArray(sphereVao_);glBindBuffer(GL_ARRAY_BUFFER,sphereVbo_);glBufferData(GL_ARRAY_BUFFER,sv.size()*sizeof(float),sv.data(),GL_STATIC_DRAW);glEnableVertexAttribArray(0);glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,6*sizeof(float),(void*)0);glEnableVertexAttribArray(1);glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,6*sizeof(float),(void*)(3*sizeof(float)));glBindVertexArray(0);glEnable(GL_DEPTH_TEST);glEnable(GL_CULL_FACE);glCullFace(GL_BACK);
}
void AirDefenseEngine::box(float x,float y,float z,float sx,float sy,float sz,float r,float g,float b){M4 model=mul(translate(x,y,z),scale(sx,sy,sz));M4 vp=mul(perspective(0.82f,float(width_)/height_,.1f,240.f),look({sinf(yaw_)*cosf(pitch_)*zoom_*20,2.1f+sinf(pitch_)*zoom_*20,cosf(yaw_)*cosf(pitch_)*zoom_*20},{0,1.0f,0}));M4 mvp=mul(vp,model);glUniformMatrix4fv(mvpLoc_,1,GL_FALSE,mvp.a);glUniformMatrix4fv(modelLoc_,1,GL_FALSE,model.a);glUniform3f(colorLoc_,r,g,b);glDrawArrays(GL_TRIANGLES,0,36);}
void AirDefenseEngine::cylinder(float x,float y,float z,float radius,float length,int axis,float r,float g,float b){ // Rounded low-poly drum, rendered as a faceted cylinder.
    float vv[24*6*6];int n=24,k=0;for(int i=0;i<n;i++){float a=2*PI*i/n,bb=2*PI*(i+1)/n;float c0=cosf(a)*radius,s0=sinf(a)*radius,c1=cosf(bb)*radius,s1=sinf(bb)*radius;float p0[3],p1[3],p2[3],p3[3];if(axis==0){float u=-length*.5f,v=length*.5f;p0[0]=u;p0[1]=c0;p0[2]=s0;p1[0]=u;p1[1]=c1;p1[2]=s1;p2[0]=v;p2[1]=c1;p2[2]=s1;p3[0]=v;p3[1]=c0;p3[2]=s0;}else{float u=-length*.5f,v=length*.5f;p0[0]=c0;p0[1]=u;p0[2]=s0;p1[0]=c1;p1[1]=u;p1[2]=s1;p2[0]=c1;p2[1]=v;p2[2]=s1;p3[0]=c0;p3[1]=v;p3[2]=s0;}float normal[3]={axis==0?0:cosf((a+bb)*.5f),axis==0?cosf((a+bb)*.5f):0,sinf((a+bb)*.5f)};float* pts[]={p0,p1,p2,p0,p2,p3};for(int j=0;j<6;j++){for(int d=0;d<3;d++)vv[k++]=pts[j][d];for(int d=0;d<3;d++)vv[k++]=normal[d];}}
    M4 model=translate(x,y,z),vp=mul(perspective(.82f,float(width_)/height_,.1f,240),look({sinf(yaw_)*cosf(pitch_)*zoom_*20,2.1f+sinf(pitch_)*zoom_*20,cosf(yaw_)*cosf(pitch_)*zoom_*20},{0,1,0}));M4 mvp=mul(vp,model);glBindVertexArray(cylinderVao_);glBindBuffer(GL_ARRAY_BUFFER,cylinderVbo_);glBufferSubData(GL_ARRAY_BUFFER,0,sizeof(vv),vv);glUniformMatrix4fv(mvpLoc_,1,GL_FALSE,mvp.a);glUniformMatrix4fv(modelLoc_,1,GL_FALSE,model.a);glUniform3f(colorLoc_,r,g,b);glDrawArrays(GL_TRIANGLES,0,n*6);glBindVertexArray(vao_);}
void AirDefenseEngine::sphere(float x,float y,float z,float s,float r,float g,float b){M4 model=mul(translate(x,y,z),scale(s,s,s));M4 vp=mul(perspective(.82f,float(width_)/height_,.1f,240.f),look({sinf(yaw_)*cosf(pitch_)*zoom_*20,2.1f+sinf(pitch_)*zoom_*20,cosf(yaw_)*cosf(pitch_)*zoom_*20},{0,1,0}));M4 mvp=mul(vp,model);glBindVertexArray(sphereVao_);glUniformMatrix4fv(mvpLoc_,1,GL_FALSE,mvp.a);glUniformMatrix4fv(modelLoc_,1,GL_FALSE,model.a);glUniform3f(colorLoc_,r,g,b);glDrawArrays(GL_TRIANGLES,0,10*16*6);glBindVertexArray(vao_);}
void AirDefenseEngine::drawVehicle(){float olive=night_?.25f:.34f; // base and suspension
    box(0,.68f,0,5.4f,.45f,2.15f,.20f,.23f,.18f);box(0,.95f,.08f,4.5f,.35f,1.9f,olive,.37f,.27f);box(-1.75f,1.35f,1.12f,1.65f,1.35f,.14f,.22f,.27f,.26f);box(-1.75f,1.82f,1.13f,1.08f,.48f,.08f,.13f,.22f,.25f);box(-1.75f,1.82f,.97f,1.08f,.48f,.08f,.13f,.22f,.25f);
    for(int ax=0;ax<4;ax++){float x=-1.9f+ax*1.22f;for(int side=-1;side<=1;side+=2){float z=side*1.1f;cylinder(x,.52f,z,.43f,.3f,0,.075f,.08f,.075f);cylinder(x,.52f,z+side*.17f,.23f,.08f,0,.35f,.35f,.3f);cylinder(x,.52f,z+side*.22f,.09f,.1f,0,.16f,.18f,.16f);for(int lug=0;lug<8;lug++){float a=lug*PI/4;cylinder(x,.52f+cosf(a)*.39f,z+sinf(a)*.39f,.06f,.34f,0,.12f,.13f,.11f);}box(x,.5f,z-side*.2f,.12f,.75f,.28f,.25f,.28f,.24f);}}
    // model-specific silhouettes and rotating weapon group
    if(vehicle_==0 || vehicle_==1){
        box(1.25f,1.35f,0,1.75f,.88f,1.75f,vehicle_==0?.31f:.27f,.34f,.24f);box(1.25f,1.83f,0,1.9f,.16f,1.95f,.25f,.29f,.21f);box(1.2f,1.38f,-.91f,1.15f,.48f,.08f,.12f,.16f,.14f);box(1.2f,1.38f,.91f,1.15f,.48f,.08f,.12f,.16f,.14f);
        auto part=[&](float x,float y,float z,float sx,float sy,float sz,float r,float g,float b){float xx=x*cosf(turret_)+z*sinf(turret_),zz=-x*sinf(turret_)+z*cosf(turret_);box(xx+1.0f,y,zz,sx,sy,sz,r,g,b);};part(0,2.0f,0,1.4f,.22f,1.4f,.28f,.31f,.23f);part(0,2.35f,0,.55f,.7f,.55f,.34f,.36f,.27f);
        // Distinct weapon stations: SM uses a compact elevated bank; S1M has separated side pods.
        if(vehicle_==0){for(int side=-1;side<=1;side+=2){part(0,2.62f,side*.76f,.62f,1.12f,.64f,.38f,.39f,.31f);for(int row=0;row<3;row++)part(0,2.6f+row*.3f,side*1.11f,.42f,.05f,.035f,.12f,.14f,.12f);}}
        else{for(int side=-1;side<=1;side+=2){part(-.15f,2.6f,side*1.08f,1.35f,.72f,.46f,.33f,.36f,.28f);for(int row=0;row<2;row++)part(-.5f+row*.62f,2.62f,side*1.32f,.52f,.045f,.035f,.12f,.14f,.12f);}part(.45f,2.52f,0,.34f,.5f,.34f,.22f,.25f,.2f);}
        part(-.12f,2.4f,0,.18f,.2f,1.8f,.23f,.25f,.2f);part(.1f,2.57f,0,1.05f,.14f,.18f,.27f,.28f,.22f); // twin cannon mount
        part(.55f,2.48f,0,.95f,.16f,.16f,.18f,.19f,.16f);part(.95f,2.35f,0,1.45f,.09f,.08f,.16f,.17f,.15f);
        // Each variant receives a different elevated radar silhouette and mount.
        part(-.7f,2.78f,0,.12f,.66f,.12f,.2f,.21f,.18f);
        if(vehicle_==0){part(-.7f,3.15f,0,.18f,.12f,1.6f,.28f,.31f,.25f);part(-.7f,3.0f,.65f,.08f,.62f,.08f,.26f,.28f,.22f);}
        else{part(-.72f,3.18f,0,.12f,.88f,.12f,.21f,.23f,.19f);part(-.72f,3.5f,0,.92f,.72f,.12f,.32f,.34f,.28f);part(-.72f,3.5f,.1f,.72f,.48f,.05f,.22f,.27f,.24f);}
    }else if(vehicle_==2){
        box(-.1f,1.31f,0,3.15f,.62f,1.8f,.29f,.32f,.25f);for(int j=0;j<4;j++){float x=.15f+j*.47f;box(x,2.13f,0,.36f,1.42f,.38f,.37f,.39f,.32f);box(x,2.87f,0,.39f,.07f,.42f,.18f,.2f,.17f);}for(int s=-1;s<=1;s+=2){box(-.3f,.45f,s*1.4f,2.8f,.12f,.36f,.2f,.21f,.19f);box(1.4f,.42f,s*1.62f,.18f,.7f,.18f,.3f,.31f,.28f);}
    }else if(vehicle_==3){
        // Tor-M2 tracks and compact rotating radar turret
        box(0,.58f,0,5.25f,.58f,2.5f,.16f,.18f,.15f);for(int s=-1;s<=1;s+=2){box(0,.5f,s*1.35f,5.1f,.62f,.22f,.11f,.13f,.12f);for(int i=0;i<7;i++)cylinder(-2.15f+i*.7f,.45f,s*1.43f,.27f,.17f,0,.27f,.29f,.25f);}
        float a=turret_;box(sinf(a)*.4f,1.45f,cosf(a)*.4f,2.4f,1.1f,2.25f,.30f,.33f,.23f);box(sinf(a)*.4f,2.18f,cosf(a)*.4f,.22f,1.2f,.22f,.24f,.27f,.22f);box(sinf(a)*.4f,2.85f,cosf(a)*.4f,1.9f,.48f,.38f,.27f,.3f,.24f);
    }else{ // Buk-M3 tracked launcher: wide hull, twin track belts, six wheels, raised canister rack
        box(0,.64f,0,5.6f,.62f,2.65f,.24f,.29f,.21f);for(int s=-1;s<=1;s+=2){box(0,.47f,s*1.43f,5.55f,.65f,.25f,.12f,.14f,.12f);for(int i=0;i<7;i++){cylinder(-2.15f+i*.7f,.45f,s*1.52f,.30f,.18f,0,.31f,.32f,.28f);cylinder(-2.15f+i*.7f,.45f,s*1.62f,.13f,.06f,0,.15f,.16f,.15f);}}
        box(.5f,1.38f,0,2.9f,.85f,2.1f,.27f,.31f,.22f);for(int s=-1;s<=1;s+=2){box(.55f,2.12f,s*.78f,2.65f,1.0f,.56f,.35f,.37f,.29f);for(int j=0;j<3;j++)box(-.5f+j*.72f,2.65f,s*.78f,.62f,.1f,.6f,.17f,.19f,.16f);}box(-1.2f,2.0f,0,.6f,.8f,.8f,.23f,.27f,.2f);
    }
    if(vehicle_==2){ // Separate 96L6E-style radar vehicle with its own chassis, cab and rotating antenna.
        float bx=8.2f,bz=-3.5f;box(bx,.66f,bz,4.7f,.38f,1.75f,.22f,.25f,.2f);box(bx-1.55f,1.22f,bz,1.25f,1.05f,1.42f,.27f,.31f,.24f);box(bx-1.52f,1.58f,bz-.72f,.83f,.35f,.07f,.13f,.22f,.24f);box(bx-1.52f,1.58f,bz+.72f,.83f,.35f,.07f,.13f,.22f,.24f);
        for(int i=0;i<4;i++)for(int side=-1;side<=1;side+=2){float wx=bx-1.7f+i*1.08f,wz=bz+side*.94f;cylinder(wx,.48f,wz,.32f,.25f,0,.07f,.08f,.07f);cylinder(wx,.48f,wz+side*.14f,.17f,.07f,0,.34f,.36f,.3f);}
        box(bx+.45f,1.15f,bz,1.45f,.62f,1.25f,.30f,.33f,.25f);box(bx+.45f,1.72f,bz,.22f,.64f,.22f,.19f,.21f,.18f);float scan=time_*.8f;box(bx+.45f+sinf(scan)*.14f,2.2f,bz+cosf(scan)*.14f,1.55f,.74f,.13f,.35f,.37f,.29f);box(bx+.45f+sinf(scan)*.14f,2.2f,bz+cosf(scan)*.14f-.08f,1.27f,.54f,.05f,.22f,.28f,.23f);
    }
    // visible independent details: lamps, mirrors, roof hatch, tow bars, surface ribs
    for(int s=-1;s<=1;s+=2){sphere(-2.45f,1.1f,s*.58f,.18f,.82f,.68f,.32f);box(-2.36f,1.55f,s*.92f,.07f,.65f,.08f,.11f,.12f,.1f);}
    for(int i=0;i<7;i++)box(-.2f+i*.27f,1.0f,1.04f,.12f,.22f,.035f,.15f,.16f,.14f);
    box(2.6f,.65f,0,.25f,.6f,.35f,.19f,.2f,.17f);
}
void AirDefenseEngine::drawTarget(const Target& t){float x=t.p.x,y=t.p.y,z=t.p.z;float c=night_?.68f:.44f;
    if(t.type==TargetType::Fpv){sphere(x,y,z,.22f,.17f,.18f,.16f);for(int s=-1;s<=1;s+=2){box(x+s*.35f,y,z,.65f,.04f,.05f,.16f,.17f,.15f);cylinder(x+s*.35f,y+.04f,z,.18f,.035f,1,.16f,.18f,.16f);}}
    else if(t.type==TargetType::Scout){box(x,y,z,1.1f,.22f,.34f,.34f,.36f,.3f);box(x,y,z,3.7f,.07f,.52f,.39f,.4f,.33f);box(x,y,z+.18f,1.2f,.05f,1.55f,.34f,.36f,.3f);box(x-.63f,y+.04f,z-.03f,.55f,.3f,.22f,.26f,.28f,.24f);}
    else if(t.type==TargetType::Strike){box(x,y,z,1.3f,.3f,.48f,.29f,.31f,.25f);box(x-.1f,y,z,3.5f,.08f,1.25f,.31f,.34f,.28f);box(x-.85f,y+.15f,z,.72f,.35f,.2f,.24f,.27f,.22f);box(x+.55f,y-.02f,z,.85f,.14f,.4f,.19f,.2f,.18f);}
    else if(t.type==TargetType::Cruise){box(x,y,z,1.75f,.22f,.24f,.48f,.42f,.31f);box(x-.1f,y-.02f,z,1.8f,.06f,1.15f,.42f,.4f,.29f);box(x+.55f,y-.08f,z,.48f,.15f,.55f,.31f,.32f,.27f);}
    else if(t.type==TargetType::Helicopter){box(x,y,z,1.5f,.45f,.52f,.34f,.36f,.3f);box(x-.65f,y+.2f,z,.18f,.42f,.48f,.22f,.24f,.21f);box(x,y+.38f,z,2.9f,.05f,.08f,.22f,.23f,.21f);box(x-.95f,y,z,.65f,.08f,.07f,.28f,.29f,.26f);cylinder(x+.63f,y,z,.15f,.12f,0,.2f,.21f,.19f);}
    else{box(x,y,z,2.8f,.45f,.7f,.38f,.4f,.34f);box(x-.1f,y,z,3.7f,.08f,1.05f,.38f,.4f,.33f);box(x+.9f,y+.05f,z,.85f,.28f,.24f,.27f,.29f,.25f);box(x-.75f,y+.12f,z,.75f,.42f,.28f,.25f,.27f,.23f);}
    (void)c;
}
void AirDefenseEngine::drawScene(){float skyR=night_?.025f:.28f,skyG=night_?.045f:.48f,skyB=night_?.09f:.64f;glClearColor(skyR,skyG,skyB,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glUseProgram(program_);glBindVertexArray(vao_);glUniform3f(lightLoc_,night_?-.3f:.4f,night_?.8f:1.f,night_?-.5f:.5f);
    // World: Novorossiysk bay, naval horizon, mountain ridges and base.
    box(0,-.42f,0,180,.25f,180,.28f,.3f,.25f);box(0,-.39f,-58,180,.2f,55,.035f,.22f,.30f);for(int i=0;i<15;i++){float x=-78+i*11.4f;float h=8+4*(.5f+.5f*sinf(i*2.1f));box(x,h*.48f,55+(i%3)*5,14,h,26,.21f,.28f,.25f);box(x,h*.86f,49+(i%3)*5,12,h*.5f,18,.28f,.34f,.29f);}
    // The base's PAG panels, wall, command cabin, mast and watch post.
    for(int x=-2;x<=2;x++)for(int z=-1;z<=1;z++)box(x*3.4f,-.26f,z*3.1f,3.25f,.14f,2.95f,.43f,.44f,.4f);
    for(int i=0;i<18;i++){float x=-17+i*2;box(x,.55f,9,1.8f,1.1f,.18f,.31f,.34f,.29f);box(x,.85f,9.14f,1.45f,.42f,.07f,.23f,.28f,.24f);}
    box(-9,1.1f,7,3.2f,2.2f,2.4f,.36f,.37f,.32f);box(-9,2.25f,7,3.3f,.16f,2.5f,.22f,.25f,.22f);box(12,3.5f,7,.35f,7,.35f,.28f,.3f,.27f);for(int h=0;h<5;h++)box(12,1.4f+h*1.0f,7,1.1f,.08f,1.1f,.38f,.39f,.34f);box(16,2,11,1.3f,4,1.3f,.32f,.34f,.29f);box(16,4.3f,11,2.3f,.5f,2.3f,.24f,.26f,.22f);
    // Port cranes on left horizon, mast + long boom.
    for(int j=0;j<3;j++){float x=-50+j*7;box(x,5,35,.45f,10,.45f,.37f,.39f,.34f);box(x+2,9,35,4.5f,.35f,.45f,.4f,.41f,.36f);box(x+3.8f,7,35,.12f,4,.12f,.26f,.28f,.24f);}
    box(-29,1,24,15,2,6,.32f,.36f,.31f);box(-31,2.7f,24,12,.15f,3,.24f,.26f,.23f); // warehouse
    drawVehicle();
    for(const auto& t:targets_)if(t.alive)drawTarget(t);
    for(const auto& m:missiles_)if(m.alive){box(m.p.x,m.p.y,m.p.z,.16f,.7f,.16f,.73f,.78f,.72f);if(m.coldStart&&m.age<.55f)sphere(m.p.x,m.p.y-.42f,m.p.z,.62f,.68f,.72f,.67f);else{sphere(m.p.x,m.p.y-.42f,m.p.z,.40f,1.f,.48f,.12f);sphere(m.p.x,m.p.y-.72f,m.p.z,.58f,.42f,.44f,.4f);}}
    for(const auto& e:explosions_){float age=e.age;float s=.25f+age*1.7f;float fade=std::max(0.f,1.f-age/1.1f);sphere(e.p.x,e.p.y,e.p.z,s,1.f,.34f+.38f*(1-fade),.08f);sphere(e.p.x,e.p.y,e.p.z,s*.62f,.9f,.78f,.42f);}
    if(radarFull_){ // stylized scan ring around the position, drawn as small glowing return markers and sweep bars
        for(int i=0;i<72;i++){float a=i*PI/36;box(cosf(a)*6,.12f,sinf(a)*6,.09f,.035f,.09f,.15f,.63f,.59f);}for(int i=0;i<static_cast<int>(targets_.size());i++){const auto&t=targets_[i];if(t.alive){float dx=t.p.x*.18f,dz=t.p.z*.12f;box(dx,.18f,dz,.28f,.05f,.28f,t.tracked?1.f:.37f,t.tracked?.25f:.88f,.33f);}}}
}
void AirDefenseEngine::spawnTarget(){Target t;int kind=(mode_==Mode::Range)?(int)(targets_.size()%6):(rand()%6);t.type=(TargetType)kind;t.id=(int)time_*10+(int)targets_.size()+1;float angle=(float(rand()%1000)/1000.f)*2*PI;t.p={sinf(angle)*(10.f+rand()%11),4.f+(rand()%9),-36.f-float(rand()%8)};float speed[]={6.5f,4.7f,5.2f,10.5f,8.7f,5.0f};t.v={-t.p.x*.045f,0, speed[kind]};const float signatures[]={.45f,.72f,.9f,.56f,1.0f,.83f};t.signature=signatures[kind];t.hp=kind==0?.65f:1;targets_.push_back(t);}
void AirDefenseEngine::fire(){if(selected_<0||selected_>=static_cast<int>(targets_.size())||!targets_[selected_].alive){for(int i=0;i<static_cast<int>(targets_.size());i++)if(targets_[i].alive&&targets_[i].tracked){selected_=i;break;}}if(selected_<0||selected_>=static_cast<int>(targets_.size())||!targets_[selected_].alive)return;auto&t=targets_[selected_];t.tracked=true;Interceptor m;m.p={0,2.8f,0};m.target=selected_;m.coldStart=vehicle_==2;m.v={0,8,0};missiles_.push_back(m);}
void AirDefenseEngine::update(float dt){if(paused_)return;time_+=dt*speed_;turret_+=dt*.42f;radarAngle_+=dt*1.2f;spawnTimer_-=dt*speed_;if(spawnTimer_<=0){if(mode_!=Mode::Range){spawnTarget();if(targets_.size()%5==0)wave_++;}else if(targets_.size()<12)spawnTarget();spawnTimer_=std::max(2.0f,7.f-wave_*.35f);}
    for(auto&e:explosions_){e.age+=dt;}explosions_.erase(std::remove_if(explosions_.begin(),explosions_.end(),[](const Explosion&e){return e.age>1.1f;}),explosions_.end());
    for(int i=0;i<(int)targets_.size();i++){auto&t=targets_[i];if(!t.alive)continue;t.phase+=dt;float detect=48.f*t.signature;float dist=sqrtf(t.p.x*t.p.x+t.p.z*t.p.z);if(dist<detect && t.p.y>1.0f)t.tracked=true;t.p.x+=t.v.x*dt*speed_;t.p.z+=t.v.z*dt*speed_;t.p.y+=sinf(t.phase*.7f)*dt*.28f;if(t.p.z>1){t.alive=false;protectedHp_=std::max(0,protectedHp_-((int)t.type==3?14:8));}}
    for(auto&m:missiles_)if(m.alive){m.age+=dt*speed_;if(m.target<0||m.target>=(int)targets_.size()||!targets_[m.target].alive){m.alive=false;continue;}Target&t=targets_[m.target];Vec3 d{t.p.x-m.p.x,t.p.y-m.p.y,t.p.z-m.p.z};float n=sqrtf(d.x*d.x+d.y*d.y+d.z*d.z);if(n<.8f){t.hp-=1.f;m.alive=false;if(t.hp<=0){t.alive=false;explosions_.push_back({t.p,0.f});kills_++;score_+=100+(int)t.type*25;if(kills_%6==0)wave_++;}continue;}float v=m.age<.55f&&m.coldStart?8.f:19.f;float q=v/std::max(.01f,n);m.p.x+=d.x*q*dt*speed_;m.p.y+=d.y*q*dt*speed_;m.p.z+=d.z*q*dt*speed_;}
    missiles_.erase(std::remove_if(missiles_.begin(),missiles_.end(),[](const Interceptor&m){return !m.alive;}),missiles_.end());if(mode_==Mode::Waves&&protectedHp_<=0)paused_=true;
}
void AirDefenseEngine::frame(float dt){if(!program_)return;dt=std::min(dt,.05f);update(dt);drawScene();}
void AirDefenseEngine::command(int a){switch(a){case 0:fire();break;case 1:if(selected_>=0&&selected_<(int)targets_.size())targets_[selected_].tracked=false;selected_=-1;for(int i=0;i<(int)targets_.size();i++)if(targets_[i].alive&&targets_[i].tracked){selected_=i;break;}if(selected_<0){float best=1e9;for(int i=0;i<(int)targets_.size();i++)if(targets_[i].alive){float d=targets_[i].p.z*targets_[i].p.z+targets_[i].p.x*targets_[i].p.x;if(d<best){best=d;selected_=i;}}if(selected_>=0)targets_[selected_].tracked=true;}break;case 2:radarFull_=!radarFull_;break;case 3:sight_=!sight_;zoom_=sight_?0.55f:1.f;break;case 4:paused_=!paused_;break;case 5:speed_=speed_==1?2:speed_==2?4:1;break;case 6:night_=!night_;break;case 7:setMode(static_cast<int>(mode_));break;}}
void AirDefenseEngine::selectVehicle(int i){vehicle_=(i%5+5)%5;}
void AirDefenseEngine::setMode(int m){mode_=(Mode)std::clamp(m,0,2);paused_=false;targets_.clear();missiles_.clear();explosions_.clear();selected_=-1;wave_=1;protectedHp_=100;score_=0;kills_=0;spawnTimer_=.1f;}
void AirDefenseEngine::setNight(bool n){night_=n;}
void AirDefenseEngine::setSpeed(int s){speed_=s;}
void AirDefenseEngine::drag(float dx,float dy){yaw_+=dx*.008f;pitch_=std::clamp(pitch_+dy*.006f,.08f,1.15f);}
void AirDefenseEngine::zoom(float z){zoom_=std::clamp(zoom_+z,.48f,1.65f);}
std::string AirDefenseEngine::radar()const{std::string out;for(const auto&t:targets_)if(t.alive&&t.tracked){char b[80];float dx=std::clamp(t.p.x/42.f,-1.f,1.f),dz=std::clamp(t.p.z/50.f,-1.f,1.f);std::snprintf(b,sizeof(b),"%.3f,%.3f,1;",dx,dz);out+=b;}for(const auto&m:missiles_)if(m.alive){char b[80];float dx=std::clamp(m.p.x/42.f,-1.f,1.f),dz=std::clamp(m.p.z/50.f,-1.f,1.f);std::snprintf(b,sizeof(b),"%.3f,%.3f,2;",dx,dz);out+=b;}return out;}
std::string AirDefenseEngine::status()const{static const char* names[]={"FPV","Разведчик","Ударный БПЛА","Крылатая ракета","Самолёт","Вертолёт"};static const char* vehicles[]={"Панцирь-СМ","Панцирь-С1М","С-400 Триумф","Тор-М2","Бук-М3"};int detected=0;for(auto&t:targets_)if(t.alive&&t.tracked)detected++;char b[256];std::snprintf(b,sizeof(b),"%s|%s|%d|%d|%d|%d|%d|%d|%s",vehicles[vehicle_],mode_==Mode::Defense?"ОБОРОНА":mode_==Mode::Waves?"ВОЛНЫ":"ПОЛИГОН",kills_,score_,wave_,protectedHp_,detected,speed_,selected_>=0&&selected_<(int)targets_.size()?names[(int)targets_[selected_].type]:"НЕТ ЗАХВАТА");return b;}
}
