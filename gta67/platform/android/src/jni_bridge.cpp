// Puente JNI reservado para F9 (GameActivity + UI Kotlin).
// Con NativeActivity no se usa, pero JNI_OnLoad es inofensivo.

#ifndef __ANDROID__
#error "jni_bridge.cpp solo compila en Android (NDK)"
#endif

#include <jni.h>

#include "gta67/core/log.h"

extern "C" {

JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void* /*reserved*/) {
  (void)vm;
  GTA67_LOG_INFO("gta67: JNI_OnLoad");
  return JNI_VERSION_1_6;
}

// Reservados F9: asset setup / UI bridge (implementación futura).
JNIEXPORT void JNICALL Java_com_gta67_app_Gta67Native_nativeReserved(JNIEnv* env, jclass) {
  (void)env;
}

}  // namespace extern "C" — (nota: bloque extern "C" correcto)
