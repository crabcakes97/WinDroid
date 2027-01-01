#include <napi/native_api.h>
#include "capabilities.hpp"
static napi_value Probe(napi_env env, napi_callback_info) {
    auto report=cronch::capabilities();
    napi_value out=nullptr;
    if(napi_create_string_utf8(env,report.c_str(),report.size(),&out)!=napi_ok) return nullptr;
    return out;
}
static napi_value Init(napi_env env,napi_value exports) {
    napi_property_descriptor desc[]={{"probe",nullptr,Probe,nullptr,nullptr,nullptr,napi_default,nullptr}};
    if(napi_define_properties(env,exports,1,desc)!=napi_ok)return nullptr;
    return exports;
}
static napi_module module={1,0,nullptr,Init,"winbridge",nullptr,{0}};
extern "C" __attribute__((constructor)) void RegisterWinBridge(){napi_module_register(&module);}
