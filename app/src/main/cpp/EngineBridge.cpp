#include "AirDefenseEngine.hpp"
#include <jni.h>
#include <mutex>
#include <sstream>

namespace { pvo::AirDefenseEngine engine; std::mutex gate; }
extern "C" JNIEXPORT void JNICALL Java_com_airdefense_pvosim_GameRenderer_nativeSurface(JNIEnv*,jobject,jint w,jint h){std::lock_guard<std::mutex> l(gate);engine.surface(w,h);}
extern "C" JNIEXPORT void JNICALL Java_com_airdefense_pvosim_GameRenderer_nativeFrame(JNIEnv*,jobject,jfloat dt){std::lock_guard<std::mutex> l(gate);engine.frame(dt);}
extern "C" JNIEXPORT void JNICALL Java_com_airdefense_pvosim_GameRenderer_nativeCommand(JNIEnv*,jobject,jint action){std::lock_guard<std::mutex> l(gate);engine.command(action);}
extern "C" JNIEXPORT void JNICALL Java_com_airdefense_pvosim_GameRenderer_nativeVehicle(JNIEnv*,jobject,jint index){std::lock_guard<std::mutex> l(gate);engine.selectVehicle(index);}
extern "C" JNIEXPORT void JNICALL Java_com_airdefense_pvosim_GameRenderer_nativeMode(JNIEnv*,jobject,jint mode){std::lock_guard<std::mutex> l(gate);engine.setMode(mode);}
extern "C" JNIEXPORT void JNICALL Java_com_airdefense_pvosim_GameRenderer_nativeNight(JNIEnv*,jobject,jboolean night){std::lock_guard<std::mutex> l(gate);engine.setNight(night);}
extern "C" JNIEXPORT void JNICALL Java_com_airdefense_pvosim_GameRenderer_nativeDrag(JNIEnv*,jobject,jfloat x,jfloat y){std::lock_guard<std::mutex> l(gate);engine.drag(x,y);}
extern "C" JNIEXPORT void JNICALL Java_com_airdefense_pvosim_GameRenderer_nativeZoom(JNIEnv*,jobject,jfloat v){std::lock_guard<std::mutex> l(gate);engine.zoom(v);}
extern "C" JNIEXPORT jstring JNICALL Java_com_airdefense_pvosim_GameRenderer_nativeStatus(JNIEnv* env,jobject){std::lock_guard<std::mutex> l(gate);return env->NewStringUTF(engine.status().c_str());}
extern "C" JNIEXPORT jstring JNICALL Java_com_airdefense_pvosim_GameRenderer_nativeRadar(JNIEnv* env,jobject){std::lock_guard<std::mutex> l(gate);return env->NewStringUTF(engine.radar().c_str());}
