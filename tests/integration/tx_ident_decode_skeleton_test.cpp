#include "sdr/tx/core/tx_replay_queue.hpp"
#include "sdr/identification/core/signal_identification.hpp"
#include "sdr/decoders/core/decoder_registry.hpp"
#include "sdr/viewers/core/viewer_models.hpp"

#include <cassert>
#include <vector>

int main() {
    using namespace sdr;

    tx::TxCapability cap{};
    cap.supported = true;
    cap.min_frequency_hz = 1000000.0;
    cap.max_frequency_hz = 1000000000.0;
    cap.supported_sample_rates = {48000.0, 250000.0};

    tx::TxReplayQueue queue(tx::TxValidationPolicy(tx::TxPolicyMode::DryRunOnly));
    tx::TxReplayJob job{"job-1", {"wf-1", "Test waveform", 137100000.0, 48000.0, 2048}, tx::TxJobState::Queued, false, ""};
    const auto accepted = queue.enqueue(cap, job);
    assert(accepted.validated);
    assert(queue.has_jobs());
    const auto popped = queue.pop_next();
    assert(popped.state == tx::TxJobState::Completed);

    identification::HeuristicSignalIdentifier identifier;
    const auto id_result = identifier.identify({34000.0, 12.0, 15.0, 0.8, 2.0, true, false, false});
    assert(!id_result.label.empty());
    assert(id_result.confidence > 0.5);

    decoders::DecoderRegistry registry;
    registry.register_decoder(std::make_shared<decoders::SstvDecoder>());
    registry.register_decoder(std::make_shared<decoders::WeatherAptDecoder>());
    registry.register_decoder(std::make_shared<decoders::AprsDecoder>());
    assert(registry.contains("sstv"));
    assert(registry.contains("weather_apt"));
    assert(registry.contains("aprs"));

    const std::vector<float> samples(128, 0.1f);
    const auto output = registry.run("weather_apt", {"session-1", 137100000.0, 48000.0}, samples);
    assert(output.success);
    assert(!output.artifacts.empty());

    viewers::ViewerRouter router;
    const auto route = router.route(output.artifacts.front());
    assert(route.kind == viewers::ViewerKind::Image);

    return 0;
}
