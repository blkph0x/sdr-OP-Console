#pragma once

#include "sdr/dsp/spectrum/psd_estimator.hpp"
#include "sdr/dsp/statistics/noise_floor_estimator.hpp"

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <optional>
#include <span>
#include <stdexcept>
#include <vector>

namespace sdr::dsp::spectrum {

struct OverlapPsdConfig {
    std::size_t fft_size {1024};
    std::size_t hop_size {512};
    std::size_t average_count {4};
};

class OverlapPsdProcessor {
public:
    explicit OverlapPsdProcessor(OverlapPsdConfig config = {}) : config_(config) {
        if (config_.fft_size == 0U || (config_.fft_size & (config_.fft_size - 1U)) != 0U) {
            throw std::invalid_argument("overlap processor fft size must be a power of two");
        }
        if (config_.hop_size == 0U || config_.hop_size > config_.fft_size) {
            throw std::invalid_argument("overlap processor hop size must be within (0, fft_size]");
        }
        if (config_.average_count == 0U) {
            throw std::invalid_argument("overlap processor average count must be non-zero");
        }
    }

    [[nodiscard]] std::vector<SpectrumFrame> process(
        std::span<const std::complex<float>> samples,
        double center_frequency_hz,
        double sample_rate_sps) {
        pending_samples_.insert(pending_samples_.end(), samples.begin(), samples.end());

        std::vector<SpectrumFrame> output;
        while (pending_samples_.size() >= config_.fft_size) {
            const std::span<const std::complex<float>> frame_span(pending_samples_.data(), config_.fft_size);
            auto frame = estimator_.compute(frame_span, center_frequency_hz, sample_rate_sps);
            accumulate_average(frame);

            if (accumulated_count_ == config_.average_count) {
                auto averaged_frame = finalize_average(frame.center_frequency_hz, frame.sample_rate_sps);
                output.push_back(std::move(averaged_frame));
            }

            pending_samples_.erase(pending_samples_.begin(), pending_samples_.begin() + static_cast<std::ptrdiff_t>(config_.hop_size));
        }
        return output;
    }

private:
    void accumulate_average(const SpectrumFrame& frame) {
        if (accumulated_linear_power_.empty()) {
            accumulated_linear_power_.assign(frame.power_db.size(), 0.0f);
        }

        for (std::size_t i = 0; i < frame.power_db.size(); ++i) {
            accumulated_linear_power_[i] += std::pow(10.0f, frame.power_db[i] / 10.0f);
        }
        ++accumulated_count_;
    }

    [[nodiscard]] SpectrumFrame finalize_average(double center_frequency_hz, double sample_rate_sps) {
        SpectrumFrame frame;
        frame.center_frequency_hz = center_frequency_hz;
        frame.sample_rate_sps = sample_rate_sps;
        frame.fft_size = accumulated_linear_power_.size();
        frame.bin_width_hz = sample_rate_sps / static_cast<double>(frame.fft_size);
        frame.power_db.resize(frame.fft_size);
        frame.average_count = accumulated_count_;

        float peak_power_db = -1.0e9f;
        std::size_t peak_bin = 0;
        for (std::size_t i = 0; i < accumulated_linear_power_.size(); ++i) {
            const auto linear_average = accumulated_linear_power_[i] / static_cast<float>(accumulated_count_);
            const auto power_db = 10.0f * std::log10(std::max(linear_average, 1.0e-12f));
            frame.power_db[i] = power_db;
            if (power_db > peak_power_db) {
                peak_power_db = power_db;
                peak_bin = i;
            }
        }

        frame.peak_bin = peak_bin;
        const auto noise = sdr::dsp::statistics::NoiseFloorEstimator::estimate(frame.power_db);
        frame.mean_noise_floor_db = noise.mean_floor_db;
        frame.median_noise_floor_db = noise.median_floor_db;

        std::fill(accumulated_linear_power_.begin(), accumulated_linear_power_.end(), 0.0f);
        accumulated_count_ = 0;
        return frame;
    }

    OverlapPsdConfig config_;
    PsdEstimator estimator_;
    std::vector<std::complex<float>> pending_samples_;
    std::vector<float> accumulated_linear_power_;
    std::size_t accumulated_count_ {0};
};

} // namespace sdr::dsp::spectrum
