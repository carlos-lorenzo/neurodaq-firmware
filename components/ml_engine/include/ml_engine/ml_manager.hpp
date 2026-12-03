#pragma once

#include "sdkconfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "dsp/dsp_types.hpp"
#include "ml_engine/ml_model.hpp"
#include "ml_engine/window_accumulator.hpp"

namespace eeg {
    template <std::size_t NumChannels, std::size_t FrameSize, std::size_t QueueCapacity, std::size_t ProcessedQueueConsumers>
    class MLManager {
    public:
        MLManager() = default;
        MLManager(
            const char* model_file_name,
            QueueHandle_t &processed_frame_queue,
            eeg::FramePool<eeg::ProcessedChunk<NumChannels, FrameSize>, QueueCapacity, ProcessedQueueConsumers> &processed_pool
        ) :
            model_(model_file_name),
            window_accumulator_(nullptr),
            processed_frame_queue_(processed_frame_queue),
            processed_pool_(processed_pool)
        {
            window_accumulator_ = std::make_unique<WindowAccumulator<NumChannels, FrameSize>>(1, FrameSize);
        }

        static void ml_task_entry(void* arg) {
            auto* self = static_cast<MLManager*>(arg);
            self->ml_task();
        }

        void ml_task() {
            for (;;) {
                ProcessedChunk<NumChannels, FrameSize>* new_data;
                if (xQueueReceive(processed_frame_queue_, &new_data, portMAX_DELAY) == pdTRUE) {

                    if (window_accumulator_->push(new_data)) {
                        model_.set_input(window_accumulator_->data());
                        model_.run();
                    }

                    processed_pool_.release(new_data);
                }
            }
        }

        void start_inference() {
            BaseType_t result = xTaskCreatePinnedToCore(
                ml_task_entry,
                "MLInferenceTask",
                4096,
                this,
                5,
                &task_handle_,
                CONFIG_EDGE_ML_CORE
            );
            configASSERT(result == pdPASS);
        }


    private:
        constexpr static auto TAG = "MLManager";
        MLModel model_;
        std::unique_ptr<WindowAccumulator<NumChannels, FrameSize>> window_accumulator_;
        QueueHandle_t &processed_frame_queue_;
        eeg::FramePool<eeg::ProcessedChunk<NumChannels, FrameSize>, QueueCapacity, ProcessedQueueConsumers> &processed_pool_;
        TaskHandle_t task_handle_{nullptr};
    };


}