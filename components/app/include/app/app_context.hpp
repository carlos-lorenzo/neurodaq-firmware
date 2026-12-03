#pragma once

// eeg::AppContext — the ownership root. Constructs and owns the frame pools, queues,
// EEGManager, EEGStreamer and ControlServer by value; every other component holds
// references into it. Member init order matters: pools and queues must exist before the
// manager and streamer that reference them. Heap-allocated once in main.cpp and never
// freed (see main.cpp).

#include <cstdint>
#include <memory>
#include <array>

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

#include "eeg_manager/eeg_manager.hpp"
#include "eeg_core/frame_pool.hpp"
#include "eeg_core/eeg_types.hpp"
#include "telemetry/eeg_streamer.hpp"
#include "control_plane/control_server.hpp"
#include "dsp/dsp_pipeline.hpp"
#include "ml_engine/ml_manager.hpp"

namespace eeg {
    constexpr std::size_t n_channels = 8; // Number of EEG channels
    constexpr std::size_t frame_size = 25; // Number of samples per EEGFrame
    constexpr std::size_t n_raw_consumers = 2;
    constexpr std::size_t n_processed_consumers = 1;
    constexpr std::size_t control_queue_capacity = 10;
    constexpr std::size_t frame_pool_capacity = 10;

    class AppContext {
    public:
        AppContext(
            const eeg::PinConfig& pin_config,
            const eeg::DeviceConfig& device_config
        );

        ~AppContext() = default;

        AppContext(const AppContext&) = delete;
        AppContext& operator=(const AppContext&) = delete;
        AppContext(AppContext&&) = delete;
        AppContext& operator=(AppContext&&) = delete;

    private:
        constexpr static auto TAG = "AppContext";

        // -------------------------------------------------------------
        // These are owned by AppContext.
        // -------------------------------------------------------------

        FramePool<
            eeg::EEGFrame,
            frame_pool_capacity,
            n_raw_consumers
        > raw_pool_{};

        FramePool<
            eeg::ProcessedChunk<n_channels, frame_size>,
            frame_pool_capacity,
            n_processed_consumers
        > processed_pool_{};

        std::array<QueueHandle_t, n_raw_consumers> raw_frame_queue_{};
        std::array<QueueHandle_t, n_processed_consumers> processed_frame_queue_{};

        QueueHandle_t control_command_queue_{nullptr};
        QueueHandle_t control_response_queue_{nullptr};

        // -------------------------------------------------------------
        // These depend on the resources above.
        // -------------------------------------------------------------

        EEGManager<
            frame_pool_capacity,
            n_raw_consumers
        > eeg_manager_;

        EEGStreamer<
            TransportType::UDP,
            frame_pool_capacity,
            n_raw_consumers
        > eeg_streamer_;

        DSPPipeline<
            n_channels,
            frame_size,
            frame_pool_capacity,
            n_raw_consumers,
            n_processed_consumers
        > dsp_pipeline_;

        std::unique_ptr<ControlServer> control_server_;

        MLManager<
            n_channels,
            frame_size,
            frame_pool_capacity,
            n_processed_consumers
        > ml_manager_;
    };

} // namespace eeg
