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

}