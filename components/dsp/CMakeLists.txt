idf_component_register(
    SRCS "src/biquad.cpp" "src/dsp_pipeline.cpp" "src/dsp_types.cpp"
    INCLUDE_DIRS "include"
    REQUIRES eeg_core freertos espressif__esp-dsp
)
