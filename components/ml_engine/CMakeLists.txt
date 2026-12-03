idf_build_get_property(component_targets __COMPONENT_TARGETS)

idf_component_get_property(espdl_dir espressif__esp-dl COMPONENT_DIR)

set(cmake_dir ${espdl_dir}/fbs_loader/cmake)
include(${cmake_dir}/utilities.cmake)

idf_component_register(
    SRCS "src/ml_model.cpp"
    INCLUDE_DIRS "include"
    REQUIRES eeg_core freertos esp_timer espressif__esp-dl
)

set(pack_model_exe ${espdl_dir}/fbs_loader/pack_espdl_models.py)
set(packed_model ${BUILD_DIR}/espdl_models/model.espdl)

set(models_dir ${CMAKE_SOURCE_DIR}/models)

file(MAKE_DIRECTORY ${BUILD_DIR}/espdl_models)
set(models)
list(APPEND models ${models_dir})

add_custom_command(
        OUTPUT ${packed_model}
        COMMENT "Move and Pack models..."
        COMMAND python ${pack_model_exe} --model_path ${models} --out_file ${packed_model}
        DEPENDS ${models}
        VERBATIM)

target_add_aligned_binary_data(${COMPONENT_LIB} ${packed_model} BINARY)