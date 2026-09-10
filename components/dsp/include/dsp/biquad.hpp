#pragma once

// NOT IMPLEMENTED — scaffolded placeholder.
// Intended: eeg::dsp::BiquadCascade, a cascade of biquad sections for on-device IIR
// filtering. On-device DSP is not implemented; all filtering is host-side today.
// Tracking: see the component status table in README.md.


#include "esp_dsp.h"

#include "dsp_types.hpp"



namespace eeg {

    template <std::size_t NumChannels, std::size_t FrameSize>
    class Biquad {


    public:
        Biquad() = default;
        explicit Biquad(BiquadCoefficients<NumChannels> coefficients) : coefficients_(coefficients) {

        }

        void process(ContiguousBuffer<NumChannels, FrameSize>& frame_data) {
            for (auto c=0; c < NumChannels; ++c) {
                // Process each channel
                dsps_biquad_f32_aes3(
                    frame_data[c].data(),
                    frame_data[c].data(),
                    static_cast<int>(FrameSize),
                    coefficients_.coefficients_.data(),
                    coefficients_.state_[c].data()
                );
            }
        }

    private:
        BiquadCoefficients<NumChannels> coefficients_;
    };



} // namespace eeg
