#pragma once

#include <ostream>
#include <cstdint>

#include <esp_log.h>
#include "sdkconfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "eeg_core/frame_pool.hpp"
#include "eeg_core/eeg_types.hpp"

#include "dsp/dsp_types.hpp"
#include "dsp/biquad.hpp"

namespace eeg {
    template <std::size_t NumChannels, std::size_t FrameSize, std::size_t QueueCapacity, std::size_t RawQueueConsumers, std::size_t ProcessedQueueConsumers>
    class DSPPipeline {
    public:
        DSPPipeline() = default;
        DSPPipeline(
            eeg::FramePool<eeg::EEGFrame, QueueCapacity, RawQueueConsumers> &raw_pool,
            QueueHandle_t &raw_frame_queue,
            eeg::FramePool<eeg::ProcessedChunk<NumChannels, FrameSize>, QueueCapacity, ProcessedQueueConsumers> &processed_pool,
            std::array<QueueHandle_t, ProcessedQueueConsumers> &processed_frame_queue
            )
            :
            raw_pool_(raw_pool),
            raw_frame_queue_(raw_frame_queue),
            processed_pool_(processed_pool),
            processed_frame_queue_(processed_frame_queue),
            biquad_filter_(),
            buffer_() {

            // Initialise the biquad filter coefficients here if needed

        }


        void process_task() {
            for (;;) {
                eeg::EEGFrame* frame;
                if (xQueueReceive(raw_frame_queue_, &frame, portMAX_DELAY) == pdTRUE) {
                    // Process the frame using the biquad filter
                    convert_frame_to_buffer(frame);
                    biquad_filter_.process(buffer_);

                    send_buffer_as_processed_chunk(frame);

                    raw_pool_.release(frame); // Release the frame back to the pool after processing
                }
            }
        }


        static void process_task_entry(void* arg) {
            auto* self = static_cast<DSPPipeline*>(arg);
            self->process_task();
        }

        void convert_frame_to_buffer(const eeg::EEGFrame* frame) {
            for (std::size_t ch = 0; ch < NumChannels; ++ch) {
                for (std::size_t sample = 0; sample < FrameSize; ++sample) {
                    // Apply microvolt scaling here if needed (multiply by value at unordered_map based on channel gain)
                    buffer_[ch][sample] = static_cast<float>(frame->samples[sample].channels[ch]);
                }
            }
        }

        void start_processing() {
            BaseType_t result = xTaskCreatePinnedToCore(
                process_task_entry,
                "EEGDSPPipelineTask",
                4096,
                this,
                5,
                &task_handle_,
                CONFIG_DSP_CORE
            );
            configASSERT(result == pdPASS);
        }

        void stop_processing() {
            if (task_handle_) {
                vTaskDelete(task_handle_);
                task_handle_ = nullptr;
            }
        }


    private:
        constexpr static auto TAG = "DSPPipeline";
        eeg::FramePool<eeg::EEGFrame, QueueCapacity, RawQueueConsumers> &raw_pool_; // Reference to the app-owned frame pool
        QueueHandle_t &raw_frame_queue_;
        eeg::FramePool<eeg::ProcessedChunk<NumChannels, FrameSize>, QueueCapacity, ProcessedQueueConsumers> &processed_pool_; // Reference to the app-owned frame pool
        std::array<QueueHandle_t, ProcessedQueueConsumers>& processed_frame_queue_;

        TaskHandle_t task_handle_{nullptr};

        Biquad<NumChannels, FrameSize> biquad_filter_;
        ContiguousBuffer<NumChannels, FrameSize> buffer_; // Buffer to hold filtered samples


        void send_buffer_as_processed_chunk(eeg::EEGFrame* original_frame) {
            ChunkMetadata metadata{};
            metadata.first_timestamp_us = original_frame->first_timestamp_us;
            metadata.last_timestamp_us = original_frame->last_timestamp_us;
            metadata.n_samples = original_frame->n_samples;

            ProcessedChunk<NumChannels, FrameSize>* processed_chunk = processed_pool_.allocate(
                metadata,
                buffer_
            );

            if (processed_chunk == nullptr) {
                ESP_LOGW(TAG, "Processed frame pool full, dropping frame");
                return;
            }

            for (std::size_t i = 0; i < ProcessedQueueConsumers; ++i) {
                if (xQueueSend(processed_frame_queue_[i], &processed_chunk, 0) != pdTRUE) {
                    ESP_LOGW(TAG, "Processed consumer queue %zu full, dropping frame", i);
                    processed_pool_.release(processed_chunk);
                }
            }

        }

        // Old version where EEGFrames were sent to the ML layer which led to the same work being done multiple times
        // void send_buffer_as_frame(eeg::EEGFrame* original_frame) {
        //     std::array<ads1299_sample_t, FrameSize> filtered_samples;
        //
        //     // Outer loop: iterate through time samples (0 to FrameSize - 1)
        //     for (std::size_t sample = 0; sample < FrameSize; ++sample) {
        //         // Start with the original sample structure (preserves metadata/status bytes)
        //         ads1299_sample_t current_sample = original_frame->samples[sample];
        //
        //         // Inner loop: update all channel values for this specific sample
        //         for (std::size_t ch = 0; ch < NumChannels; ++ch) {
        //             current_sample.channels[ch] = static_cast<int32_t>(buffer_[ch][sample]);
        //         }
        //
        //         filtered_samples[sample] = current_sample;
        //     }
        //
        //     // Allocate processed frame using .data() so it matches the raw pointer constructor
        //     eeg::EEGFrame* processed_frame = processed_pool_.allocate(
        //         filtered_samples.data(),
        //         original_frame->n_samples,
        //         original_frame->first_timestamp_us,
        //         original_frame->last_timestamp_us,
        //         original_frame->dropped_count,
        //         original_frame->overflow_count
        //     );
        //
        //     if (processed_frame == nullptr) {
        //         ESP_LOGW(TAG, "Processed frame pool full, dropping frame");
        //         return;
        //     }
        //
        //     for (std::size_t i = 0; i < ProcessedQueueConsumers; ++i) {
        //         if (xQueueSend(processed_frame_queue_[i], &processed_frame, 0) != pdTRUE) {
        //             ESP_LOGW(TAG, "Processed consumer queue %zu full, dropping frame", i);
        //             processed_pool_.release(processed_frame);
        //         }
        //     }
        // }

    };

} // namespace eeg
