#include <jni.h>
#include <string>
#include "launcher_ui.hpp"

namespace {
LauncherUI g_ui;

std::string jstrToStd(JNIEnv* env, jstring s) {
    if (!s) return "";
    const char* c = env->GetStringUTFChars(s, nullptr);
    std::string out = c ? c : "";
    if (c) env->ReleaseStringUTFChars(s, c);
    return out;
}
} // namespace

extern "C" {

JNIEXPORT jboolean JNICALL
Java_com_picori_launcher_LauncherGLSurfaceView_nativeInit(
    JNIEnv* env, jobject /*thiz*/, jstring configPath, jstring defaultRomPath) {
    return g_ui.init(jstrToStd(env, configPath), jstrToStd(env, defaultRomPath)) ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT void JNICALL
Java_com_picori_launcher_LauncherGLSurfaceView_nativeResize(
    JNIEnv* /*env*/, jobject /*thiz*/, jint width, jint height) {
    g_ui.onResize(width, height);
}

JNIEXPORT jint JNICALL
Java_com_picori_launcher_LauncherGLSurfaceView_nativeRender(
    JNIEnv* /*env*/, jobject /*thiz*/) {
    LauncherAction act = g_ui.render();
    if (act != LauncherAction::None) {
        g_ui.consumeAction();
    }
    return static_cast<jint>(act);
}

JNIEXPORT void JNICALL
Java_com_picori_launcher_LauncherGLSurfaceView_nativeTouch(
    JNIEnv* /*env*/, jobject /*thiz*/, jint action, jfloat x, jfloat y) {
    g_ui.onTouch(action, x, y);
}

JNIEXPORT void JNICALL
Java_com_picori_launcher_LauncherGLSurfaceView_nativeOnRomUpdated(
    JNIEnv* env, jobject /*thiz*/, jstring romPath) {
    g_ui.onRomUpdated(jstrToStd(env, romPath));
}

JNIEXPORT void JNICALL
Java_com_picori_launcher_LauncherGLSurfaceView_nativeSetStatus(
    JNIEnv* env, jobject /*thiz*/, jstring message, jboolean isError) {
    g_ui.setStatusBanner(jstrToStd(env, message), isError == JNI_TRUE);
}

JNIEXPORT void JNICALL
Java_com_picori_launcher_LauncherGLSurfaceView_nativeShutdown(
    JNIEnv* /*env*/, jobject /*thiz*/) {
    g_ui.shutdown();
}

} // extern "C"
