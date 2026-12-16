#pragma once
#include <GLES3/gl3.h>
#include <cstdint>
#include <string>
#include <vector>

namespace pvo {
enum class Mode : int { Defense=0, Waves=1, Range=2 };
enum class TargetType : int { Fpv, Scout, Strike, Cruise, Aircraft, Helicopter };
struct Vec3 { float x=0, y=0, z=0; };
struct Target {
    TargetType type=TargetType::Scout; Vec3 p{}, v{}; float phase=0, hp=1, signature=1;
    bool alive=true, tracked=false; int id=0;
};
struct Interceptor { Vec3 p{}, v{}; int target=-1; float age=0; bool alive=true, coldStart=false; };
struct Explosion { Vec3 p{}; float age=0; };
class AirDefenseEngine {
public:
    void surface(int width, int height);
    void frame(float dt);
    void command(int action);
    void selectVehicle(int index);
    void setMode(int mode);
    void setNight(bool night);
    void setSpeed(int multiplier);
    void drag(float dx, float dy);
    void zoom(float amount);
    std::string status() const;
    std::string radar() const;
    int score() const { return score_; }
    int kills() const { return kills_; }
private:
    void initGl(); void drawScene(); void spawnTarget(); void fire(); void update(float dt);
    void box(float x,float y,float z,float sx,float sy,float sz, float r,float g,float b);
    void cylinder(float x,float y,float z,float radius,float length,int axis,float r,float g,float b);
    void sphere(float x,float y,float z,float scale,float r,float g,float b);
    void drawVehicle(); void drawTarget(const Target& t); void drawRadar();
    GLuint program_=0, vao_=0, vbo_=0, cylinderVao_=0, cylinderVbo_=0, sphereVao_=0, sphereVbo_=0; GLint mvpLoc_=-1, modelLoc_=-1, colorLoc_=-1, lightLoc_=-1;
    int width_=1,height_=1, vehicle_=0, wave_=1, score_=0,kills_=0, protectedHp_=100;
    int selected_=-1,speed_=1; Mode mode_=Mode::Defense;
    bool night_=false, paused_=false, radarFull_=false, sight_=false;
    float time_=0, spawnTimer_=1.8f, yaw_=0.0f, pitch_=0.42f, zoom_=1.0f, turret_=0, radarAngle_=0;
    std::vector<Target> targets_; std::vector<Interceptor> missiles_; std::vector<Explosion> explosions_;
};
}
