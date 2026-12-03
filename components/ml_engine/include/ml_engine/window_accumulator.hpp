#pragma once

#include "dsp/dsp_types.hpp"

namespace eeg {
    template <std::size_t NumChannels, std::size_t FrameSize>
    class WindowAccumulator {
    public:

        WindowAccumulator() = default;
        WindowAccumulator(const int samples_per_update, const int window_size) :
        samples_per_update_(samples_per_update),
        window_size_(window_size)
        {
            for (int ch = 0; ch < NumChannels; ++ch) {
                auto& v = data_[ch];
                v.resize(window_size_);
            }
        }
        [[nodiscard]] bool push(ProcessedChunk<NumChannels, FrameSize>* processed_chunk) {
            metadata_ = processed_chunk->metadata_;
            const size_t n = metadata_.n_samples;
            for (int ch = 0; ch < NumChannels; ++ch) {
                auto& v = data_[ch];
                std::move(v.begin() + n, v.end(), v.begin());
                std::copy(
                    processed_chunk->processed_data_[ch].begin(),
                    processed_chunk->processed_data_[ch].end(),
                    v.end() - n
                );
            }


            if (samples_remaining_ <= 0) {
                samples_remaining_ = samples_per_update_;
                return true;
            }
            --samples_remaining_;
            return false;
        }
        std::vector<float> data() {
            std::vector<float> input;

            input.reserve(8 * window_size_);

            for (const auto& channel : data_) {
                input.insert(input.end(), channel.begin(), channel.end());
            }

            return input;
        }

    private:
        constexpr static auto TAG = "WindowAccumulator";
        int samples_per_update_ = 1;
        int samples_remaining_ = samples_per_update_;
        int window_size_ = 0;

        std::array<std::vector<float>, NumChannels> data_;
        eeg::ChunkMetadata metadata_{};

    };
} // namespace eeg
