// Copyright (c) 2026 b00t0x. BSD-3-Clause.
#pragma once
#include <string.h>

namespace XeDataPolicy {
enum class Client { None, Compiler, WebKitGPU };
// Identity comes from the running process's kernel code-signing state, never
// Info.plist, a basename, or caller-provided metadata. Safari updates and moves
// must not require enumerating executable locations.
inline bool webKitGPU(const char *identity, bool platformBinary, bool valid) {
    return platformBinary && valid && identity && !strcmp(identity, "com.apple.WebKit.GPU");
}
inline bool service(const char *path, Client client = Client::Compiler) {
    // Compiler access keeps its original exact-path contract. WebKit has no
    // path-based fallback: even a familiar location must pass signature checks.
    return client == Client::Compiler && path && !strcmp(path,
        "/System/Library/Frameworks/Metal.framework/Versions/A/"
        "XPCServices/MTLCompilerService.xpc/Contents/MacOS/MTLCompilerService");
}
inline bool file(const char *path, bool executable) {
    if (!path) return false;
    // vn_getpath may expose the Data mount rather than its firmlink.
    constexpr const char data[] = "/System/Volumes/Data";
    if (!strncmp(path, data, sizeof(data)-1)) path += sizeof(data)-1;
    if (!executable && (!strcmp(path, "/Library/GPUBundles/XeCompilerAdapter.bundle") ||
        !strcmp(path, "/Library/GPUBundles/XeCompilerAdapter.bundle/Contents") ||
        !strcmp(path, "/Library/GPUBundles/XeCompilerAdapter.bundle/Contents/MacOS"))) return true;
    constexpr const char dir[] = "/Library/GPUBundles/XeCompilerAdapter.bundle/Contents/";
    if (strncmp(path, dir, sizeof(dir)-1)) return false;
    path += sizeof(dir)-1;
    if (!strcmp(path, "MacOS/adapter.dylib") || !strcmp(path, "MacOS/libigc-tgl.dylib")) return true;
    return !executable && (!strcmp(path, "MacOS/runtime.igc64.bc") || !strcmp(path, "Info.plist"));
}
struct Decoders {
    bool vp9;
    bool av1;
};
template <typename Registry>
inline void publishVP9(Registry *entry, bool enabled) {
    if (enabled && !entry->getProperty("IOGVAXDecode"))
        entry->setProperty("IOGVAXDecode", "2");
}
inline Client clientForFile(const char *path, bool executable, Decoders codecs = {}) {
    if (file(path, executable)) return Client::Compiler;
    // WebKit already permits Data reads; allow executable maps of fixed GPU images.
    if (!path || !executable) return Client::None;
    constexpr const char data[] = "/System/Volumes/Data";
    if (!strncmp(path, data, sizeof(data)-1)) path += sizeof(data)-1;
    if (codecs.av1 && !strcmp(path, "/Library/GPUBundles/XeAV1.bundle/Contents/MacOS/XeAV1"))
        return Client::WebKitGPU;
    constexpr const char va[] = "/Library/GPUBundles/AppleIntelTGLGraphicsVADriver.bundle/Contents/MacOS/";
    if (!strncmp(path, va, sizeof(va)-1)) {
        path += sizeof(va)-1;
        return !strcmp(path, "AppleIntelTGLGraphicsVADriver") || !strcmp(path, "TGLVA") || !strcmp(path, "P") ||
            (codecs.vp9 && !strcmp(path, "V9")) ?
            Client::WebKitGPU : Client::None;
    }
    constexpr const char metal[] = "/Library/GPUBundles/AppleIntelTGLGraphicsMTLDriver.bundle/Contents/MacOS/";
    if (strncmp(path, metal, sizeof(metal)-1)) return Client::None;
    path += sizeof(metal)-1;
    if (codecs.av1 && (!strcmp(path, "XeAV1Ldr") || !strcmp(path, "CS")))
        return Client::WebKitGPU;
    return !strcmp(path, "AppleIntelTGLGraphicsMTLDriver") || !strcmp(path, "descriptor.dylib") ||
        !strcmp(path, "impostor.dylib") || !strcmp(path, "libigdmd.dylib") ? Client::WebKitGPU : Client::None;
}
inline bool readOnly(int mode) { return mode == 1; } // FREAD, no create/truncate/write flags.
inline bool executeOnly(int prot, int flags) {
    return (prot == 4 || prot == 5) && (flags & 3) == 2; // RX/X, MAP_PRIVATE.
}
}
