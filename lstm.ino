#include <Arduino.h>
#include "model_lstm.h"

#include <TensorFlowLite_ESP32.h>
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/micro/micro_error_reporter.h"
#include "tensorflow/lite/micro/all_ops_resolver.h"
#include "tensorflow/lite/schema/schema_generated.h"

// 🔴 INTENTIONALLY SMALL TENSOR ARENA (WILL CAUSE FAILURE)
constexpr int kTensorArenaSize = 20 * 1024;   // Reduced from 200KB to 20KB
uint8_t tensor_arena[kTensorArenaSize];

tflite::MicroErrorReporter micro_error_reporter;
tflite::AllOpsResolver resolver;

const tflite::Model* model = nullptr;
tflite::MicroInterpreter* interpreter = nullptr;

TfLiteTensor* input = nullptr;
TfLiteTensor* output = nullptr;

void setup() {

    Serial.begin(115200);
    delay(2000);

    Serial.println("Initializing LSTM Model...");

    model = tflite::GetModel(lstm_model);

    // Check model schema compatibility
    if (model->version() != TFLITE_SCHEMA_VERSION) {
        Serial.println("Model schema mismatch!");
        while (1);
    }

    interpreter = new tflite::MicroInterpreter(
        model,
        resolver,
        tensor_arena,
        kTensorArenaSize,
        &micro_error_reporter
    );

    // 🔴 This will FAIL because arena is too small
    TfLiteStatus allocate_status = interpreter->AllocateTensors();

    if (allocate_status != kTfLiteOk) {
        Serial.println("❌ Tensor allocation FAILED!");
        Serial.println("Model too large for ESP32 memory.");
        Serial.println("New lightweight model required.");
        while (1);   // Stop execution
    }

    input = interpreter->input(0);
    output = interpreter->output(0);

    Serial.println("LSTM Model Loaded Successfully");
}

void loop() {

    // This part will never run because allocation fails
    for (int i = 0; i < 30 * 8; i++) {
        input->data.f[i] = 0.1;
    }

    TfLiteStatus invoke_status = interpreter->Invoke();

    if (invoke_status != kTfLiteOk) {
        Serial.println("Inference Failed!");
        return;
    }

    float reconstruction_error = 0;

    for (int i = 0; i < 30 * 8; i++) {
        float diff = input->data.f[i] - output->data.f[i];
        reconstruction_error += diff * diff;
    }

    reconstruction_error /= (30 * 8);

    Serial.print("Reconstruction Error: ");
    Serial.println(reconstruction_error);

    delay(3000);
}