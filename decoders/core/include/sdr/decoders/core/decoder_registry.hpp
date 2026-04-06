#pragma once

#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace sdr::decoders {

enum class DecoderArtifactType {
    Text,
    Image,
    Audio,
    Telemetry,
    Packets
};

struct DecoderArtifact {
    DecoderArtifactType type{DecoderArtifactType::Text};
    std::string name;
    std::string payload;
};

struct DecoderContext {
    std::string session_id;
    double center_frequency_hz{0.0};
    double sample_rate_sps{0.0};
};

struct DecoderOutput {
    std::string decoder_id;
    bool success{false};
    std::vector<DecoderArtifact> artifacts;
};

class IDecoder {
public:
    virtual ~IDecoder() = default;
    virtual std::string_view id() const = 0;
    virtual DecoderOutput decode(const DecoderContext& context, const std::vector<float>& samples) const = 0;
};

class DecoderRegistry {
public:
    void register_decoder(std::shared_ptr<IDecoder> decoder) {
        decoders_[std::string(decoder->id())] = std::move(decoder);
    }

    [[nodiscard]] bool contains(std::string_view id) const {
        return decoders_.contains(std::string(id));
    }

    [[nodiscard]] std::vector<std::string> ids() const {
        std::vector<std::string> result;
        result.reserve(decoders_.size());
        for (const auto& [id, _] : decoders_) {
            result.push_back(id);
        }
        return result;
    }

    [[nodiscard]] DecoderOutput run(std::string_view id, const DecoderContext& context, const std::vector<float>& samples) const {
        const auto it = decoders_.find(std::string(id));
        if (it == decoders_.end()) {
            return DecoderOutput{std::string(id), false, {{DecoderArtifactType::Text, "error", "decoder_not_found"}}};
        }
        return it->second->decode(context, samples);
    }

private:
    std::map<std::string, std::shared_ptr<IDecoder>> decoders_;
};

class SstvDecoder final : public IDecoder {
public:
    [[nodiscard]] std::string_view id() const override { return "sstv"; }

    [[nodiscard]] DecoderOutput decode(const DecoderContext&, const std::vector<float>& samples) const override {
        DecoderOutput output{};
        output.decoder_id = "sstv";
        output.success = !samples.empty();
        output.artifacts.push_back({DecoderArtifactType::Image, "sstv_preview", output.success ? "image_artifact_stub" : ""});
        return output;
    }
};

class WeatherAptDecoder final : public IDecoder {
public:
    [[nodiscard]] std::string_view id() const override { return "weather_apt"; }

    [[nodiscard]] DecoderOutput decode(const DecoderContext&, const std::vector<float>& samples) const override {
        DecoderOutput output{};
        output.decoder_id = "weather_apt";
        output.success = !samples.empty();
        output.artifacts.push_back({DecoderArtifactType::Image, "apt_image", output.success ? "weather_image_stub" : ""});
        output.artifacts.push_back({DecoderArtifactType::Telemetry, "apt_lines", output.success ? "telemetry_stub" : ""});
        return output;
    }
};

class AprsDecoder final : public IDecoder {
public:
    [[nodiscard]] std::string_view id() const override { return "aprs"; }

    [[nodiscard]] DecoderOutput decode(const DecoderContext&, const std::vector<float>& samples) const override {
        DecoderOutput output{};
        output.decoder_id = "aprs";
        output.success = !samples.empty();
        output.artifacts.push_back({DecoderArtifactType::Packets, "aprs_frames", output.success ? "frame_stub" : ""});
        return output;
    }
};

} // namespace sdr::decoders
