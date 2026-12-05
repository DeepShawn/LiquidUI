#include "liquidui.h"

#include <android/bitmap.h>
#include <jni.h>
#include <cstdint>
#include <cstddef>
#include <string>

namespace {

LiquidUI* model(jlong handle) { return reinterpret_cast<LiquidUI*>(handle); }

jstring javaString(JNIEnv* env, const char* value) {
    const auto length = static_cast<jsize>(std::char_traits<char>::length(value));
    jbyteArray bytes = env->NewByteArray(length);
    if (!bytes) return nullptr;
    env->SetByteArrayRegion(bytes, 0, length, reinterpret_cast<const jbyte*>(value));
    jclass type = env->FindClass("java/lang/String");
    jmethodID init = env->GetMethodID(type, "<init>", "([BLjava/lang/String;)V");
    auto result = static_cast<jstring>(env->NewObject(type, init, bytes, env->NewStringUTF("UTF-8")));
    env->DeleteLocalRef(bytes);
    return result;
}

}

extern "C" JNIEXPORT jlong JNICALL Java_io_github_deepshawn_liquidui_MainActivity_create(JNIEnv*, jclass) {
    return reinterpret_cast<jlong>(liquidui_create());
}

extern "C" JNIEXPORT void JNICALL Java_io_github_deepshawn_liquidui_MainActivity_destroy(JNIEnv*, jclass, jlong handle) {
    liquidui_destroy(model(handle));
}

extern "C" JNIEXPORT void JNICALL Java_io_github_deepshawn_liquidui_MainActivity_appearance(
    JNIEnv*, jclass, jlong handle, jboolean dark, jboolean reduced) {
    liquidui_theme(model(handle), dark);
    liquidui_reduce_motion(model(handle), reduced);
}

extern "C" JNIEXPORT jboolean JNICALL Java_io_github_deepshawn_liquidui_MainActivity_draw(
    JNIEnv* env, jclass, jlong handle, jobject bitmap, jfloat scale, jdouble time) {
    AndroidBitmapInfo info{};
    if (AndroidBitmap_getInfo(env, bitmap, &info) != ANDROID_BITMAP_RESULT_SUCCESS || info.format != ANDROID_BITMAP_FORMAT_RGBA_8888) return false;
    void* data = nullptr;
    if (AndroidBitmap_lockPixels(env, bitmap, &data) != ANDROID_BITMAP_RESULT_SUCCESS) return false;
    const auto* frame = liquidui_draw(model(handle), int(info.width), int(info.height), scale, time);
    for (uint32_t y = 0; y < info.height; ++y) {
        auto* row = reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(data) + info.stride * y);
        for (uint32_t x = 0; x < info.width; ++x) {
            const auto pixel = frame[static_cast<size_t>(y) * info.width + x];
            row[x] = (pixel & 0xff00ff00u) | ((pixel >> 16) & 0x000000ffu) | ((pixel << 16) & 0x00ff0000u);
        }
    }
    AndroidBitmap_unlockPixels(env, bitmap);
    return liquidui_needs_frame(model(handle));
}

extern "C" JNIEXPORT void JNICALL Java_io_github_deepshawn_liquidui_MainActivity_pointer(
    JNIEnv*, jclass, jlong handle, jint phase, jfloat x, jfloat y, jboolean touch) {
    liquidui_pointer(model(handle), static_cast<LiquidUIPointer>(phase), x, y, touch);
}

extern "C" JNIEXPORT void JNICALL Java_io_github_deepshawn_liquidui_MainActivity_scroll(
    JNIEnv*, jclass, jlong handle, jfloat x, jfloat y, jfloat delta) {
    liquidui_scroll(model(handle), x, y, delta);
}

extern "C" JNIEXPORT jboolean JNICALL Java_io_github_deepshawn_liquidui_MainActivity_key(
    JNIEnv*, jclass, jlong handle, jint key, jint modifiers) {
    return liquidui_key(model(handle), static_cast<LiquidUIKey>(key), unsigned(modifiers));
}

extern "C" JNIEXPORT jobjectArray JNICALL Java_io_github_deepshawn_liquidui_MainActivity_field(
    JNIEnv* env, jclass, jlong handle) {
    LiquidUIField field{};
    if (!liquidui_field(model(handle), &field)) return nullptr;
    jclass stringType = env->FindClass("java/lang/String");
    jobjectArray result = env->NewObjectArray(3, stringType, nullptr);
    env->SetObjectArrayElement(result, 0, javaString(env, field.text));
    env->SetObjectArrayElement(result, 1, javaString(env, field.label));
    env->SetObjectArrayElement(result, 2, env->NewStringUTF(field.search ? "search" : "done"));
    return result;
}

extern "C" JNIEXPORT void JNICALL Java_io_github_deepshawn_liquidui_MainActivity_text(
    JNIEnv* env, jclass, jlong handle, jbyteArray bytes) {
    const auto size = env->GetArrayLength(bytes);
    auto* data = env->GetByteArrayElements(bytes, nullptr);
    if (!data) return;
    std::string input(reinterpret_cast<const char*>(data), size);
    env->ReleaseByteArrayElements(bytes, data, JNI_ABORT);
    liquidui_text(model(handle), input.c_str());
}

extern "C" JNIEXPORT jstring JNICALL Java_io_github_deepshawn_liquidui_MainActivity_takeCopy(
    JNIEnv* env, jclass, jlong handle) {
    if (const auto* value = liquidui_take_copy(model(handle))) return javaString(env, value);
    return nullptr;
}

extern "C" JNIEXPORT jstring JNICALL Java_io_github_deepshawn_liquidui_MainActivity_takeUrl(
    JNIEnv* env, jclass, jlong handle) {
    if (const auto* value = liquidui_take_url(model(handle))) return env->NewStringUTF(value);
    return nullptr;
}
