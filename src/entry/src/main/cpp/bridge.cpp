#include "napi/native_api.h"
#include "timeline.h"

void RegisterTablet(napi_env, napi_value);
namespace {
napi_value Probe(napi_env env, napi_callback_info) {
    napi_value result;
    try {
        if (napi_create_double(env, pfh::probeTimeline(), &result) == napi_ok) {
            return result;
        }
    } catch (...) {
        napi_throw_error(env, nullptr, "HRK timeline failed");
        return nullptr;
    }
    napi_throw_error(env, nullptr, "Cannot create timeline result");
    return nullptr;
}

napi_value Init(napi_env env, napi_value exports) {
    napi_property_descriptor method = {
        "probeTimeline", nullptr, Probe, nullptr, nullptr, nullptr, napi_default, nullptr
    };
    if (napi_define_properties(env, exports, 1, &method) != napi_ok) {
        napi_throw_error(env, nullptr, "Cannot register probeTimeline");
        return nullptr;
    }
    RegisterTablet(env, exports);
    return exports;
}

napi_module module = {1, 0, nullptr, Init, "entry", nullptr, {nullptr}};
}

extern "C" __attribute__((constructor)) void RegisterEntry() {
    napi_module_register(&module);
}
