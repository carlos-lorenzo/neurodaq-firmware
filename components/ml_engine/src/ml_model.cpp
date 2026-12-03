#include <cstdio>
#include "esp_log.h"
#include "esp_err.h"
#include "esp_timer.h"

#include "dl_model_base.hpp"

#include "ml_engine/ml_model.hpp"
namespace eeg {
    MLModel::MLModel() : model_(nullptr) {

        model_ = std::make_unique<dl::Model>(reinterpret_cast<const char *>(model_espdl), "model.espdl", fbs::MODEL_LOCATION_IN_FLASH_RODATA);
        input_ = model_->get_inputs().begin()->second;
        output_ = model_->get_outputs().begin()->second;
        ESP_LOGI(TAG, "Model loaded successfully. Input size: %d elements.", input_->get_size());
    }

    MLModel::MLModel(const char *model_file_name) {
        // Create model, and, input, and output pointers
        model_ = std::make_unique<dl::Model>(reinterpret_cast<const char *>(model_espdl), model_file_name, fbs::MODEL_LOCATION_IN_FLASH_RODATA);
        input_ = model_->get_inputs().begin()->second;
        output_ = model_->get_outputs().begin()->second;
        ESP_LOGI(TAG, "Model loaded successfully. Input size: %d elements.", input_->get_size());
    }

    void MLModel::test_inference() {
        // Test run
        fbs::FbsModel *fbs_model = model_->get_fbs_model();
        fbs_model->load_map();
        std::string input_name = model_->get_inputs().begin()->first;

        dl::TensorBase *test_input = fbs_model->get_test_input_tensor(input_name);
        model_->test();
        int64_t start_time = esp_timer_get_time();
        model_->run(test_input);
        int64_t end_time = esp_timer_get_time();
        ESP_LOGI(TAG, "Model test inference time: %lld us", end_time - start_time);
    }

    void MLModel::set_input(const std::vector<float>& raw_float_data) {
        if (!input_) {
            ESP_LOGE(TAG, "Input tensor not initialized.");
            return;
        }
        // Maybe move quantisation accumulator side

        size_t model_input_size = input_->get_size();


        // Prevent buffer overflows if the incoming vector is too large
        size_t elements_to_process = std::min(raw_float_data.size(), model_input_size);

        // Get a pointer to the model's internal data array.
        // Cast it to int8_t (or int16_t depending on your model configuration)
        int8_t* quantized_buffer = reinterpret_cast<int8_t*>(input_->get_element_ptr());

        // Fetch the scale factor (exponent) dynamically from the model's configuration
        int tensor_exponent = input_->get_exponent();

        // Perform element-wise quantization into the model's pre-allocated memory
        for (size_t i = 0; i < elements_to_process; ++i) {
            quantized_buffer[i] = dl::quantize<int8_t>(
                raw_float_data[i],
                DL_RESCALE(tensor_exponent)
            );
        }
    }

    void MLModel::run() {
        model_->run();
    }

    dl::TensorBase* MLModel::get_output() const {
        return output_;
    }
}
