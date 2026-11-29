#include <napi.h>

#include <exception>
#include <string>

#include "ModelSession.hpp"

namespace {

AIOne::ModelSession session;

}

Napi::Value LoadModel(const Napi::CallbackInfo& info) {
    auto env = info.Env();

    if (info.Length() < 1 || !info[0].IsString()) {
        Napi::TypeError::New(env, "Expected a model path").ThrowAsJavaScriptException();
        return env.Null();
    }

    try {
        session.loadModel(info[0].As<Napi::String>().Utf8Value());
    } catch (const std::exception& e) {
        Napi::Error::New(env, e.what()).ThrowAsJavaScriptException();
        return env.Null();
    }

    return env.Undefined();
}

Napi::Value Generate(const Napi::CallbackInfo& info) {
    auto env = info.Env();

    if (!session.isLoaded()) {
        Napi::Error::New(env, "No model loaded; call loadModel() first")
            .ThrowAsJavaScriptException();
        return env.Null();
    }

    if (info.Length() < 1 || !info[0].IsString()) {
        Napi::TypeError::New(env, "Expected a prompt string").ThrowAsJavaScriptException();
        return env.Null();
    }

    auto prompt = info[0].As<Napi::String>().Utf8Value();
    unsigned int maxTokens = 128;

    if (info.Length() > 1 && info[1].IsNumber())
        maxTokens = info[1].As<Napi::Number>().Uint32Value();

    try {
        auto result = session.generate(prompt, maxTokens);
        return Napi::String::New(env, result.output.content);
    } catch (const std::exception& e) {
        Napi::Error::New(env, e.what()).ThrowAsJavaScriptException();
        return env.Null();
    }
}

Napi::Value SetSystemPrompt(const Napi::CallbackInfo& info) {
    auto env = info.Env();

    if (info.Length() < 1 || !info[0].IsString()) {
        Napi::TypeError::New(env, "Expected a system prompt string").ThrowAsJavaScriptException();
        return env.Null();
    }

    session.setSystemPrompt(info[0].As<Napi::String>().Utf8Value());
    return env.Undefined();
}

Napi::Value UnloadModel(const Napi::CallbackInfo& info) {
    session.unloadModel();
    return info.Env().Undefined();
}

Napi::Value IsLoaded(const Napi::CallbackInfo& info) {
    return Napi::Boolean::New(info.Env(), session.isLoaded());
}

Napi::Object Init(Napi::Env env, Napi::Object exports) {
    exports.Set("loadModel", Napi::Function::New(env, LoadModel));
    exports.Set("generate", Napi::Function::New(env, Generate));
    exports.Set("setSystemPrompt", Napi::Function::New(env, SetSystemPrompt));
    exports.Set("unloadModel", Napi::Function::New(env, UnloadModel));
    exports.Set("isLoaded", Napi::Function::New(env, IsLoaded));
    return exports;
}

NODE_API_MODULE(mylibrary, Init)