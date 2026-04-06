#include "sdr/decoders/core/decoder_registry.hpp"

#include <algorithm>

namespace sdr::decoders::core {

void DecoderRegistry::register_decoder(std::shared_ptr<IDecoder> decoder) {
    if (!decoder) {
        return;
    }
    const auto it = std::find_if(decoders_.begin(), decoders_.end(), [&](const auto& existing) {
        return existing && existing->id() == decoder->id();
    });
    if (it == decoders_.end()) {
        decoders_.push_back(std::move(decoder));
    }
}

std::shared_ptr<IDecoder> DecoderRegistry::find(std::string_view id) const {
    const auto it = std::find_if(decoders_.begin(), decoders_.end(), [&](const auto& existing) {
        return existing && existing->id() == id;
    });
    return it == decoders_.end() ? nullptr : *it;
}

std::vector<std::string> DecoderRegistry::list_ids() const {
    std::vector<std::string> ids;
    ids.reserve(decoders_.size());
    for (const auto& decoder : decoders_) {
        if (decoder) {
            ids.emplace_back(decoder->id());
        }
    }
    return ids;
}

DecodePlan build_decode_plan(const DecoderContext& context) {
    DecodePlan plan{};
    const auto signal_it = context.hints.find("signal_family");
    plan.signal_family = signal_it == context.hints.end() ? std::string{"unknown"} : signal_it->second;

    if (plan.signal_family == "sstv" || plan.signal_family == "image_analog") {
        plan.decoder_ids = {"sstv"};
    } else if (plan.signal_family == "weather_apt" || plan.signal_family == "weather_satellite") {
        plan.decoder_ids = {"weather_apt", "sstv"};
    } else if (plan.signal_family == "aprs" || plan.signal_family == "afsk" ||
               plan.signal_family == "packet_radio") {
        plan.decoder_ids = {"aprs"};
    } else if (plan.signal_family == "p25" || plan.signal_family == "p25_control") {
        plan.decoder_ids = {"p25"};
    } else if (plan.signal_family == "connect_plus" || plan.signal_family == "dmr_connect_plus") {
        plan.decoder_ids = {"connect_plus"};
    } else if (plan.signal_family == "capacity_max" || plan.signal_family == "dmr_capacity_max") {
        plan.decoder_ids = {"capacity_max"};
    } else {
        plan.decoder_ids = {"aprs", "sstv", "weather_apt", "p25", "connect_plus", "capacity_max"};
    }

    return plan;
}

DecoderPipeline::DecoderPipeline(std::shared_ptr<DecoderRegistry> registry)
    : registry_(std::move(registry)) {}

std::vector<DecoderArtifact> DecoderPipeline::run(const DecoderContext& context,
                                                  const std::vector<float>& samples) const {
    std::vector<DecoderArtifact> artifacts;
    if (!registry_) {
        return artifacts;
    }

    const auto plan = build_decode_plan(context);
    for (const auto& id : plan.decoder_ids) {
        const auto decoder = registry_->find(id);
        if (!decoder) {
            continue;
        }
        auto decoded = decoder->decode(context, samples);
        artifacts.insert(artifacts.end(), decoded.begin(), decoded.end());
    }
    return artifacts;
}

} // namespace sdr::decoders::core
