// Android presentation adapter; RAITH is a separately packed BOOT image.
#include <jni.h>
#include <android/native_window_jni.h>
#include <android/log.h>
#include <chrono>
#include <memory>
#include <mutex>
#include <set>
#include <vector>
#include "target/posix/bootloader.h"
#include "raith_kernel.h"
#include "raith_image.h"
#include "spectacle.h"
#include "show.h"

namespace
{
    constexpr uint32_t W = Show::W, H = Show::H, COUNT = W * H;
    using Clock = std::chrono::steady_clock;
    std::mutex session;

    struct Application
    {
        JNIEnv* env;
        jobject activity;
        jmethodID running;
        ANativeWindow* window;
        Spectacle show{W, H};
        std::vector<uint8_t> pixels = std::vector<uint8_t>(COUNT * 2);
        std::vector<uint16_t> artwork = std::vector<uint16_t>(COUNT);
        Clock::time_point start = Clock::now(), last = start;
        unsigned frames = 0, fps_frames = 0;
        uint64_t first_hash = 0;
        std::set<uint64_t> chapters;

        Application(JNIEnv* e, jobject a, jmethodID r, ANativeWindow* w)
            : env(e), activity(a), running(r), window(w) {}
    };

    int32_t render(void* user, uint16_t* dst, uint32_t w, uint32_t h)
    {
        auto& a = *static_cast<Application*>(user);
        if (w != W || h != H) return -1;
        double t;
        if (a.window)
        {
            if (!a.env->CallBooleanMethod(a.activity, a.running)) return 0;
            if (a.env->ExceptionCheck()) return -2;
            t = std::chrono::duration<double>(Clock::now() - a.start).count();
        }
        else
        {
            if (a.frames == 30) return 0;
            t = (a.frames / 3) * 12 + 4 + (a.frames % 3 == 1 ? .25 : 0.);
        }
        try { return Show::frame(a.show, t, dst) ? 1 : -3; }
        catch (...) { return -4; }
    }

    // Test the actual big-endian RAITH buffer, not the source artwork alone.
    int32_t verify(Application& a, const uint8_t* src)
    {
        uint64_t hash = 14695981039346656037ull;
        std::set<uint16_t> colors;
        for (uint32_t i = 0; i < COUNT; ++i)
        {
            uint16_t p = uint16_t(src[i*2]) << 8 | src[i*2+1];
            if (p != a.artwork[i]) return -1;
            hash = (hash ^ src[i*2]) * 1099511628211ull;
            hash = (hash ^ src[i*2+1]) * 1099511628211ull;
            if (i % 8 == 0) colors.insert(p);
        }
        unsigned chapter = a.frames / 3, sample = a.frames % 3;
        if (sample == 0)
        {
            unsigned minimum = (chapter == 1 || chapter == 2 || chapter == 4 || chapter == 6) ? 12 : 400;
            if (colors.size() <= minimum) return -2;
            a.first_hash = hash;
            a.chapters.insert(hash);
        }
        else if (sample == 1 ? hash == a.first_hash : hash != a.first_hash) return -3;
        return 0;
    }

    int32_t present(void* user, const uint8_t* src, uint32_t w, uint32_t h)
    {
        auto& a = *static_cast<Application*>(user);
        if (w != W || h != H) return -1;
        if (!a.window)
        {
            try { if (verify(a, src)) return -2; }
            catch (...) { return -3; }
        }
        else
        {
            ANativeWindow_Buffer buffer{};
            if (ANativeWindow_lock(a.window, &buffer, nullptr)) return -4;
            if (buffer.format != WINDOW_FORMAT_RGBA_8888 || buffer.width != int(W) ||
                buffer.height != int(H) || buffer.stride < int(W) || !buffer.bits)
            {
                ANativeWindow_unlockAndPost(a.window);
                return -5;
            }

            // Android owns the surface. Convert the contract's RGB565 bytes
            // to RGBA only at the presentation boundary, respecting stride.
            for (uint32_t y = 0; y < H; ++y)
            {
                auto* out = static_cast<uint8_t*>(buffer.bits) + size_t(y) * buffer.stride * 4;
                for (uint32_t x = 0; x < W; ++x)
                {
                    uint32_t i = (y * W + x) * 2;
                    unsigned p = unsigned(src[i]) << 8 | src[i+1];
                    unsigned r = p >> 11, g = (p >> 5) & 63, b = p & 31;
                    *out++ = (r << 3) | (r >> 2);
                    *out++ = (g << 2) | (g >> 4);
                    *out++ = (b << 3) | (b >> 2);
                    *out++ = 255;
                }
            }
            if (ANativeWindow_unlockAndPost(a.window)) return -6;
            if (++a.fps_frames && Clock::now() - a.last >= std::chrono::seconds(1))
            {
                auto now = Clock::now();
                __android_log_print(ANDROID_LOG_INFO, "ATUM_SPECTACLE", "%.2f FPS",
                    a.fps_frames / std::chrono::duration<double>(now - a.last).count());
                a.last = now;
                a.fps_frames = 0;
            }
        }
        ++a.frames;
        return 0;
    }

    const char* boot(JNIEnv* env, jobject activity, jmethodID running,
                     ANativeWindow* window, const char* path, bool install)
    {
        std::lock_guard<std::mutex> guard(session);
        Application a(env, activity, running, window);
        if (!a.show.valid()) return "SPECTACLE FAIL | artwork";
        if (window && ANativeWindow_setBuffersGeometry(window, W, H, WINDOW_FORMAT_RGBA_8888))
            return "SPECTACLE FAIL | surface geometry";

        RaithKernelContext ctx{1, W, H, a.pixels.data(), COUNT*2, a.artwork.data(),
            COUNT, &a, render, present};
        PosixBootloader loader(path, &ctx);
        if (loader.capacity() < sizeof(raith_image)) return "SPECTACLE FAIL | storage";

        // Only the pinned, locally compiled image is accepted for execution.
        // Stored boot never installs or repairs bytes.
        for (uint32_t i = 0; i < sizeof(raith_image); ++i)
        {
            uint8_t old;
            if (!loader.read(i, &old)) return "SPECTACLE FAIL | read";
            if (old != raith_image[i] && (!install || !loader.write(i, raith_image[i])))
                return "SPECTACLE FAIL | image mismatch or write";
        }
        for (uint32_t i = 0; i < sizeof(raith_image); ++i)
        {
            uint8_t old;
            if (!loader.read(i, &old) || old != raith_image[i]) return "SPECTACLE FAIL | verify";
        }
        a.start = a.last = Clock::now();
        int32_t result = -99;
        if (!loader.boot(0, &result) || result != 0) return "SPECTACLE FAIL | native RAITH boot";
        if (window) return a.frames ? "SPECTACLE PASS | native presentation" : "SPECTACLE STOP | no frames";
        if (a.frames != 30 || a.chapters.size() != 10) return "SPECTACLE FAIL | chapter coverage";
        return install ? "SPECTACLE INSTALL PASS | 10 chapters | 30 frames" :
                         "SPECTACLE STORED PASS | 10 chapters | 30 frames";
    }

    jstring run(JNIEnv* env, jobject activity, jstring path, jboolean install, jobject surface)
    {
        if (!path) return env->NewStringUTF("SPECTACLE FAIL | path");
        const char* p = env->GetStringUTFChars(path, nullptr);
        if (!p) return nullptr;
        ANativeWindow* window = surface ? ANativeWindow_fromSurface(env, surface) : nullptr;
        jmethodID running = nullptr;
        if (window)
        {
            jclass cls = env->GetObjectClass(activity);
            if (cls) { running = env->GetMethodID(cls, "isRunning", "()Z"); env->DeleteLocalRef(cls); }
        }
        const char* status = "SPECTACLE FAIL | surface";
        if (!surface || (window && running))
        {
            try { status = boot(env, activity, running, window, p, install == JNI_TRUE); }
            catch (...) { status = "SPECTACLE FAIL | native exception"; }
        }
        if (window) ANativeWindow_release(window);
        env->ReleaseStringUTFChars(path, p);
        if (env->ExceptionCheck()) return nullptr;
        return env->NewStringUTF(status);
    }
}

extern "C" JNIEXPORT jstring JNICALL
Java_org_atum_ports_android_MainActivity_nativeSpectacleCheck(JNIEnv* env, jclass,
    jstring path, jboolean install)
{
    return run(env, nullptr, path, install, nullptr);
}

extern "C" JNIEXPORT jstring JNICALL
Java_org_atum_ports_android_SpectacleActivity_nativeRun(JNIEnv* env, jobject activity,
    jstring path, jboolean install, jobject surface)
{
    return run(env, activity, path, install, surface);
}
