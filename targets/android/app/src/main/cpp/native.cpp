#include <jni.h>
#include <vector>
#include "acceptance.h"

namespace
{
    jbyteArray bytes(JNIEnv* env, const uint8_t* data, jsize size)
    {
        jbyteArray result = env->NewByteArray(size);
        if (result)
            env->SetByteArrayRegion(result, 0, size, reinterpret_cast<const jbyte*>(data));
        return result;
    }
}

extern "C" JNIEXPORT jbyteArray JNICALL
Java_org_atum_ports_android_MainActivity_nativeSpark(JNIEnv* env, jclass)
{
    uint8_t bitmap[64];
    return spark(bitmap) ? bytes(env, bitmap, sizeof(bitmap)) : nullptr;
}

extern "C" JNIEXPORT jbyteArray JNICALL
Java_org_atum_ports_android_MainActivity_nativeFlame(JNIEnv* env, jclass, jbyteArray logo)
{
    if (!logo || env->GetArrayLength(logo) != 512 * 512 * 2) return nullptr;
    try
    {
        std::vector<uint8_t> source(512 * 512 * 2), verified(source.size());
        env->GetByteArrayRegion(logo, 0, source.size(), reinterpret_cast<jbyte*>(source.data()));
        if (env->ExceptionCheck() || !flame(source.data(), source.size(), verified.data()))
            return nullptr;
        return bytes(env, verified.data(), verified.size());
    }
    catch (...) { return nullptr; }
}

extern "C" JNIEXPORT jstring JNICALL
Java_org_atum_ports_android_MainActivity_nativeBurner(JNIEnv* env, jclass,
                                                     jstring path, jboolean install)
{
    if (!path) return env->NewStringUTF("BURNER FAIL | path");
    const char* value = env->GetStringUTFChars(path, nullptr);
    if (!value) return nullptr;
    const char* status;
    try { status = burner(value, install == JNI_TRUE); }
    catch (...) { status = "BURNER FAIL | native exception"; }
    env->ReleaseStringUTFChars(path, value);
    return env->NewStringUTF(status);
}
