#pragma once
// ANR is a separately installed NGX-compatible D3D12 provider. Do not load it
// through NVIDIA's driver NGX or replace the bundled NVIDIA feature library.
#include <nvsdk_ngx.h>
#include <nvsdk_ngx_defs_dlssg.h>
#include <variant>
#include <unordered_map>
#include <string>
#include <filesystem>
#include <type_traits>
#include <cmath>
#include <limits>
#include <utility>
#include <iterator>

namespace Magpie {
class AnrParameters final : public NVSDK_NGX_Parameter {
    using Value = std::variant<unsigned long long, float, double, unsigned int, int,
        ID3D11Resource*, ID3D12Resource*, void*>;
    std::unordered_map<std::string, Value> _values;
    template<class T> NVSDK_NGX_Result ReadNumber(const char* key, T* out) const {
        if (!key || !out) return NVSDK_NGX_Result_Fail;
        const auto it = _values.find(key);
        if (it == _values.end()) return NVSDK_NGX_Result_Fail;
        return std::visit([&](auto v) {
            using V = decltype(v);
            if constexpr (std::is_arithmetic_v<V>) {
                if constexpr (std::is_same_v<T,V>) {
                    *out = v;
                    return NVSDK_NGX_Result_Success;
                } else {
                    if constexpr (std::is_integral_v<T>) {
                        const double n = static_cast<double>(v);
                        if (!std::isfinite(n) || n < static_cast<double>((std::numeric_limits<T>::lowest)()) ||
                            n >= std::ldexp(1.0, std::numeric_limits<T>::digits)) return NVSDK_NGX_Result_Fail;
                    }
                    *out = static_cast<T>(v);
                    return NVSDK_NGX_Result_Success;
                }
            } else {
                return NVSDK_NGX_Result_Fail;
            }
        }, it->second);
    }
    template<class T> NVSDK_NGX_Result ReadPointer(const char* key, T** out) const {
        if (!key || !out) return NVSDK_NGX_Result_Fail;
        const auto it = _values.find(key);
        if (it == _values.end()) return NVSDK_NGX_Result_Fail;
        return std::visit([&](auto v) {
            using V = decltype(v);
            if constexpr (std::is_pointer_v<V> && (std::is_same_v<T*,V> ||
                std::is_same_v<T,void> || std::is_same_v<V,void*>)) {
                *out = static_cast<T*>(v);
                return NVSDK_NGX_Result_Success;
            } else {
                return NVSDK_NGX_Result_Fail;
            }
        }, it->second);
    }
public:
#define MP_ANR_NUMBER(T) \
    void Set(const char* k, T v) override { if (k) _values.insert_or_assign(k, Value(v)); } \
    NVSDK_NGX_Result Get(const char* k, T* v) const override { return ReadNumber(k,v); }
    MP_ANR_NUMBER(unsigned long long)
    MP_ANR_NUMBER(float)
    MP_ANR_NUMBER(double)
    MP_ANR_NUMBER(unsigned int)
    MP_ANR_NUMBER(int)
#undef MP_ANR_NUMBER
#define MP_ANR_POINTER(T) \
    void Set(const char* k, T* v) override { if (k) _values.insert_or_assign(k, Value(v)); } \
    NVSDK_NGX_Result Get(const char* k, T** v) const override { return ReadPointer(k,v); }
    MP_ANR_POINTER(ID3D11Resource)
    MP_ANR_POINTER(ID3D12Resource)
    MP_ANR_POINTER(void)
#undef MP_ANR_POINTER
    void Reset() override { _values.clear(); }
};

class AnrProvider final {
    HMODULE _module = nullptr;
public:
    using InitFn = NVSDK_NGX_Result(NVSDK_CONV*)(unsigned long long, const wchar_t*, ID3D12Device*, NVSDK_NGX_Version, const NVSDK_NGX_FeatureCommonInfo*);
    using PopulateFn = NVSDK_NGX_Result(NVSDK_CONV*)(NVSDK_NGX_Parameter*);
    using CreateFn = NVSDK_NGX_Result(NVSDK_CONV*)(ID3D12GraphicsCommandList*, NVSDK_NGX_Feature, NVSDK_NGX_Parameter*, NVSDK_NGX_Handle**);
    using EvalFn = NVSDK_NGX_Result(NVSDK_CONV*)(ID3D12GraphicsCommandList*, const NVSDK_NGX_Handle*, NVSDK_NGX_Parameter*, PFN_NVSDK_NGX_ProgressCallback);
    using ReleaseFn = NVSDK_NGX_Result(NVSDK_CONV*)(NVSDK_NGX_Handle*);
    InitFn init = nullptr;
    PopulateFn populate = nullptr;
    CreateFn create = nullptr;
    EvalFn evaluate = nullptr;
    ReleaseFn release = nullptr;
    AnrParameters params;
    AnrProvider() = default;
    AnrProvider(const AnrProvider&) = delete;
    AnrProvider& operator=(const AnrProvider&) = delete;
    // Keep a loaded provider mapped for the process lifetime: the beta public
    // replay host exposes no provider shutdown contract. Restart to change DLL.
    bool Load() {
        wchar_t path[32768]{};
        const DWORD n = GetModuleFileNameW(nullptr, path, static_cast<DWORD>(std::size(path)));
        if (!n || n >= std::size(path)) return false;
        const auto dll = std::filesystem::path(path).parent_path() / L"ANR" / L"dlssg" / L"nvngx_dlssg.dll";
        static HMODULE module = LoadLibraryExW(dll.c_str(), nullptr,
            LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
        _module = module;
        if (!_module) return false;
        init = reinterpret_cast<InitFn>(GetProcAddress(_module, "NVSDK_NGX_D3D12_Init_Ext"));
        populate = reinterpret_cast<PopulateFn>(GetProcAddress(_module, "NVSDK_NGX_D3D12_PopulateParameters_Impl"));
        create = reinterpret_cast<CreateFn>(GetProcAddress(_module, "NVSDK_NGX_D3D12_CreateFeature"));
        evaluate = reinterpret_cast<EvalFn>(GetProcAddress(_module, "NVSDK_NGX_D3D12_EvaluateFeature"));
        release = reinterpret_cast<ReleaseFn>(GetProcAddress(_module, "NVSDK_NGX_D3D12_ReleaseFeature"));
        return init && create && evaluate && release;
    }
};
}
