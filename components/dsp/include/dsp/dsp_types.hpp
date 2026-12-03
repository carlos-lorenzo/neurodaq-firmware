#pragma once

#include <array>

namespace eeg {

    template <std::size_t NumChannels>
    struct BiquadCoefficients {
        std::array<float, 5> coefficients_; // b0, b1, b2, a1, a2
        std::array<std::array<float, 2>, NumChannels> state_; // Intermediate state variables used in Direct Form II Transposed implementation

        BiquadCoefficients() : coefficients_{0.3128587f, 0.0f, -0.3128587f, -1.30454579f, 0.37428259f} { // 4-38 Hz bandpass filter coefficients for 250 SPS
            for (auto& channel_state : state_) {
                channel_state.fill(0.0f);
            }
        }


        BiquadCoefficients(const std::initializer_list<float> &coefficients) : coefficients_() {
            std::size_t i = 0;
            for (const auto &c : coefficients) {
                if (i < 5) {
                    coefficients_[i] = c;
                }
                ++i;
            }

            for (auto& channel_state : state_) {
                channel_state.fill(0.0f);
            }
        }
    };

    template <std::size_t NumChannels, std::size_t FrameSize>
    using ContiguousBuffer = std::array<std::array<float, FrameSize>, NumChannels>;

    struct ChunkMetadata {
        std::size_t n_samples;
        int64_t first_timestamp_us;
        int64_t last_timestamp_us;
    };

    template <std::size_t NumChannels, std::size_t FrameSize>
    struct ProcessedChunk {
        ChunkMetadata metadata_;
        ContiguousBuffer<NumChannels, FrameSize> processed_data_;

        ProcessedChunk() : metadata_(), processed_data_() {}

        ProcessedChunk(const ChunkMetadata &metadata, const ContiguousBuffer<NumChannels, FrameSize>& processed_data)
        :
        metadata_(metadata),
        processed_data_(processed_data) {

        }
    };

}