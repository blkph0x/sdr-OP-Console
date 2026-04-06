#pragma once
#include "sdr/plugins/sdk/plugin_api.hpp"
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#if defined(_WIN32)
#include <windows.h>
#else
#include <dlfcn.h>
#endif
namespace sdr::plugins::shared {
class DynamicLibrary {
public:
    DynamicLibrary() = default;
    explicit DynamicLibrary(const std::filesystem::path& path) { open(path); }
    DynamicLibrary(const DynamicLibrary&) = delete;
    DynamicLibrary& operator=(const DynamicLibrary&) = delete;
    DynamicLibrary(DynamicLibrary&& other) noexcept { *this = std::move(other); }
    DynamicLibrary& operator=(DynamicLibrary&& other) noexcept { if (this != &other) { close(); handle_ = other.handle_; other.handle_ = nullptr; path_ = std::move(other.path_);} return *this; }
    ~DynamicLibrary() { close(); }
    void open(const std::filesystem::path& path) {
        close();
#if defined(_WIN32)
        handle_ = static_cast<void*>(::LoadLibraryW(path.wstring().c_str()));
        if (handle_ == nullptr) throw std::runtime_error("failed to load dynamic library");
#else
        handle_ = ::dlopen(path.c_str(), RTLD_NOW);
        if (handle_ == nullptr) throw std::runtime_error(::dlerror());
#endif
        path_ = path.string();
    }
    template <typename T> [[nodiscard]] T symbol(const char* name) const {
        if (handle_ == nullptr) throw std::runtime_error("library not open");
#if defined(_WIN32)
        auto* result = ::GetProcAddress(static_cast<HMODULE>(handle_), name);
        if (result == nullptr) throw std::runtime_error(std::string("missing symbol: ") + name);
        return reinterpret_cast<T>(result);
#else
        ::dlerror(); auto* result = ::dlsym(handle_, name); if (const char* err = ::dlerror(); err != nullptr) throw std::runtime_error(err); return reinterpret_cast<T>(result);
#endif
    }
    void close() noexcept {
        if (handle_ != nullptr) {
#if defined(_WIN32)
            ::FreeLibrary(static_cast<HMODULE>(handle_));
#else
            ::dlclose(handle_);
#endif
            handle_ = nullptr;
        }
        path_.clear();
    }
private:
    void* handle_ {nullptr};
    std::string path_;
};
class PluginInstance final : public sdr::plugins::sdk::IDetectorPlugin {
public:
    PluginInstance(DynamicLibrary library, sdr::plugins::sdk::CreateDetectorPluginFn create_fn) : library_(std::move(library)), instance_(create_fn()) { if (instance_ == nullptr) throw std::runtime_error("plugin factory returned null"); }
    [[nodiscard]] const sdr::plugins::sdk::PluginDescriptor& descriptor() const noexcept override { return instance_->descriptor(); }
    [[nodiscard]] sdr::plugins::sdk::DetectorFactory create_detector_factory() const override { return instance_->create_detector_factory(); }
private:
    DynamicLibrary library_;
    std::unique_ptr<sdr::plugins::sdk::IDetectorPlugin> instance_;
};
inline std::shared_ptr<sdr::plugins::sdk::IDetectorPlugin> load_detector_plugin(const std::filesystem::path& path) {
    DynamicLibrary library(path);
    auto create_fn = library.symbol<sdr::plugins::sdk::CreateDetectorPluginFn>("sdr_create_detector_plugin");
    return std::make_shared<PluginInstance>(std::move(library), create_fn);
}
} // namespace sdr::plugins::shared
