#pragma once

#include <cstdio>
#include <memory>

#include "esp_log.h"
#include "esp_err.h"

#include "dl_model_base.hpp"

extern const std::uint8_t model_espdl[] asm("_binary_model_espdl_start");

namespace eeg {

    class MLModel {
    public:
        MLModel();

        explicit MLModel(const char* model_file_name);
        void test_inference();
        void set_input(const std::vector<float>& raw_float_data);
        void run();
        dl::TensorBase* get_output() const;

    private:
        constexpr static auto TAG = "MLModel";
        std::unique_ptr<dl::Model> model_;
        dl::TensorBase* input_;
        dl::TensorBase* output_;
    };

} // namespace eeg
