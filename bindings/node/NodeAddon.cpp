#include <napi.h>

#include <chrono>
#include <ctime>
#include <exception>
#include <fstream>
#include <string>
#include <vector>

#include "ModelSession.hpp"

namespace {

AIOne::ModelSession session;

void LogException(const char* operation, const std::exception& e) {
    std::ofstream log("aione-node-errors.log", std::ios::app);
    if (!log.is_open()) return;

    std::time_t now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    std::string timestamp = std::ctime(&now);
    if (!timestamp.empty() && timestamp.back() == '\n') timestamp.pop_back();

    log << "[" << timestamp << "] " << operation << ": " << e.what() << '\n';
}

Napi::Object MakeGenerationResult(Napi::Env env, const TextGenResult& result) {
    auto object = Napi::Object::New(env);
    object.Set("output", Napi::String::New(env, result.output.content));
    object.Set("reasoning", Napi::String::New(env, result.reasoning.content));
    return object;
}

}

Napi::Value LoadModel(const Napi::CallbackInfo& info) {
    auto env = info.Env();

    if (info.Length() < 1 || !info[0].IsString()) {
        Napi::TypeError::New(env, "Expected a model path").ThrowAsJavaScriptException();
        return env.Null();
    }

    try {
        AIOne::LoadOptions loadOptions;
        if (info.Length() > 1 && info[1].IsObject()) {
            auto obj = info[1].As<Napi::Object>();
            if (obj.Has("gpuLayers") && obj.Get("gpuLayers").IsNumber()) {
                loadOptions.gpuLayers = obj.Get("gpuLayers").As<Napi::Number>().Int32Value();
            }
            if (obj.Has("contextLength") && obj.Get("contextLength").IsNumber()) {
                loadOptions.contextLength = obj.Get("contextLength").As<Napi::Number>().Uint32Value();
            }
            if (obj.Has("noHost") && obj.Get("noHost").IsBoolean()) {
                loadOptions.noHost = obj.Get("noHost").As<Napi::Boolean>().Value();
            }
        }

        session.loadModelWithOptions(
            info[0].As<Napi::String>().Utf8Value(),
            loadOptions
        );
    } catch (const std::exception& e) {
        LogException("native call", e);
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
        LogException("native call", e);
        Napi::Error::New(env, e.what()).ThrowAsJavaScriptException();
        return env.Null();
    }
}

Napi::Value GenerateWithReasoning(const Napi::CallbackInfo& info) {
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
        return MakeGenerationResult(env, result);
    } catch (const std::exception& e) {
        LogException("native call", e);
        Napi::Error::New(env, e.what()).ThrowAsJavaScriptException();
        return env.Null();
    }
}

Napi::Value GenerateChat(const Napi::CallbackInfo& info) {
    auto env = info.Env();

    if (!session.isLoaded()) {
        Napi::Error::New(env, "No model loaded; call loadModel() first")
            .ThrowAsJavaScriptException();
        return env.Null();
    }

    if (info.Length() < 1 || !info[0].IsArray()) {
        Napi::TypeError::New(env, "Expected an array of chat messages").ThrowAsJavaScriptException();
        return env.Null();
    }

    auto messagesValue = info[0].As<Napi::Array>();
    std::vector<Message> messages;

    for (uint32_t i = 0; i < messagesValue.Length(); ++i) {
        Napi::Value item = messagesValue[i];

        if (!item.IsObject()) {
            Napi::TypeError::New(env, "Expected chat messages to be objects").ThrowAsJavaScriptException();
            return env.Null();
        }

        auto object = item.As<Napi::Object>();
        auto role = object.Get("role");
        auto content = object.Get("content");

        if (!role.IsString() || !content.IsString()) {
            Napi::TypeError::New(env, "Expected chat message role and content to be strings").ThrowAsJavaScriptException();
            return env.Null();
        }

        auto roleText = role.As<Napi::String>().Utf8Value();
        auto contentText = content.As<Napi::String>().Utf8Value();

        if (roleText == "user")
            messages.emplace_back(Role::User, contentText);
        else if (roleText == "assistant")
            messages.emplace_back(Role::Assistant, contentText);
        else {
            Napi::TypeError::New(env, "Expected role to be 'user' or 'assistant'").ThrowAsJavaScriptException();
            return env.Null();
        }
    }

    unsigned int maxTokens = 128;

    if (info.Length() > 1 && info[1].IsNumber())
        maxTokens = info[1].As<Napi::Number>().Uint32Value();

    try {
        auto result = session.generateChat(messages, maxTokens);
        return Napi::String::New(env, result.output.content);
    } catch (const std::exception& e) {
        LogException("native call", e);
        Napi::Error::New(env, e.what()).ThrowAsJavaScriptException();
        return env.Null();
    }
}

Napi::Value GenerateChatWithReasoning(const Napi::CallbackInfo& info) {
    auto env = info.Env();

    if (!session.isLoaded()) {
        Napi::Error::New(env, "No model loaded; call loadModel() first")
            .ThrowAsJavaScriptException();
        return env.Null();
    }

    if (info.Length() < 1 || !info[0].IsArray()) {
        Napi::TypeError::New(env, "Expected an array of chat messages").ThrowAsJavaScriptException();
        return env.Null();
    }

    auto messagesValue = info[0].As<Napi::Array>();
    std::vector<Message> messages;

    for (uint32_t i = 0; i < messagesValue.Length(); ++i) {
        Napi::Value item = messagesValue[i];

        if (!item.IsObject()) {
            Napi::TypeError::New(env, "Expected chat messages to be objects").ThrowAsJavaScriptException();
            return env.Null();
        }

        auto object = item.As<Napi::Object>();
        auto role = object.Get("role");
        auto content = object.Get("content");

        if (!role.IsString() || !content.IsString()) {
            Napi::TypeError::New(env, "Expected chat message role and content to be strings").ThrowAsJavaScriptException();
            return env.Null();
        }

        auto roleText = role.As<Napi::String>().Utf8Value();
        auto contentText = content.As<Napi::String>().Utf8Value();

        if (roleText == "user")
            messages.emplace_back(Role::User, contentText);
        else if (roleText == "assistant")
            messages.emplace_back(Role::Assistant, contentText);
        else {
            Napi::TypeError::New(env, "Expected role to be 'user' or 'assistant'").ThrowAsJavaScriptException();
            return env.Null();
        }
    }

    unsigned int maxTokens = 128;

    if (info.Length() > 1 && info[1].IsNumber())
        maxTokens = info[1].As<Napi::Number>().Uint32Value();

    try {
        auto result = session.generateChat(messages, maxTokens);
        return MakeGenerationResult(env, result);
    } catch (const std::exception& e) {
        LogException("native call", e);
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

Napi::Value SetReasoningEnabled(const Napi::CallbackInfo& info) {
    auto env = info.Env();

    if (info.Length() < 1 || !info[0].IsBoolean()) {
        Napi::TypeError::New(env, "Expected a boolean").ThrowAsJavaScriptException();
        return env.Null();
    }

    session.setReasoningEnabled(info[0].As<Napi::Boolean>().Value());
    return env.Undefined();
}

Napi::Value ClearContext(const Napi::CallbackInfo& info) {
    auto env = info.Env();

    try {
        session.clearContext();
    } catch (const std::exception& e) {
        LogException("native call", e);
        Napi::Error::New(env, e.what()).ThrowAsJavaScriptException();
        return env.Null();
    }

    return env.Undefined();
}

Napi::Value GetGPUDeviceName(const Napi::CallbackInfo& info) {
    auto env = info.Env();
    std::string gpuName = session.getGPUDeviceName();
    return Napi::String::New(env, gpuName);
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
    exports.Set("generateWithReasoning", Napi::Function::New(env, GenerateWithReasoning));
    exports.Set("generateChat", Napi::Function::New(env, GenerateChat));
    exports.Set("generateChatWithReasoning", Napi::Function::New(env, GenerateChatWithReasoning));
    exports.Set("setSystemPrompt", Napi::Function::New(env, SetSystemPrompt));
    exports.Set("setReasoningEnabled", Napi::Function::New(env, SetReasoningEnabled));
    exports.Set("clearContext", Napi::Function::New(env, ClearContext));
    exports.Set("unloadModel", Napi::Function::New(env, UnloadModel));
    exports.Set("isLoaded", Napi::Function::New(env, IsLoaded));
    exports.Set("getGPUDeviceName", Napi::Function::New(env, GetGPUDeviceName));
    return exports;
}

NODE_API_MODULE(mylibrary, Init)