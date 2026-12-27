#pragma once

#include <nlohmann/json.hpp>
#include <RTNeural/RTNeural.h>

class RT_LSTM
{
public:
    RT_LSTM() = default;

    void reset();

    /** Whether this is a model for this plugin, with all its weights. */
    static bool isValid(const nlohmann::json& weights_json);
    /** Only for a valid one. */
    void load_json(const nlohmann::json& weights_json);
    template <typename T1>
    
    void set_weights(T1 model, const nlohmann::json& weights_json);

    void process(const float* inData, float* outData, int numSamples);
    void process(const float* inData, float param, float* outData, int numSamples);

    int input_size = 1;
    float previousParam1 = 0.0;
    float steppedValue1 = 0.0;
    bool changedParam1 = false;
    
private:
    RTNeural::ModelT<float, 1, 1,
        RTNeural::LSTMLayerT<float, 1, 40>,
        RTNeural::DenseT<float, 40, 1>> model;

    RTNeural::ModelT<float, 2, 1,
        RTNeural::LSTMLayerT<float, 2, 40>,
        RTNeural::DenseT<float, 40, 1>> model_cond1;

    // Pre-Allowcate arrays for feeding the models
    alignas(16) float inArray1[4] = { 0.0, 0.0, 0.0, 0.0 }; // read as one vector of four
};
