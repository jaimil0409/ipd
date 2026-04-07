#include <Arduino.h>
#include <math.h>


const int WINDOW_SIZE = 50;           
const float MAX_PHYSICAL_CHANGE = 15.0f; 
const int CALIBRATION_SAMPLES = 300; 
float depth_buffer[WINDOW_SIZE];
int head = 0;
float smoothed_depth = -1.0f;
float last_raw_depth = -1.0f;
const float alpha = 0.3f; 
int w_count = 0;
float w_mean = 0.0f;
float w_M2 = 0.0f;
float dynamic_threshold = 0.0f;
bool is_calibrated = false;

float getTemperature() {
    
    return 28.5f;
}

float getRawPingMicroseconds() {
    
    return 875.0f; 
}

void setup() {
    Serial.begin(115200);
    Serial.println("System Boot: Edge-AI Liquid Anomaly Detector");
    Serial.println("Initializing hardware and filling buffers...");
}

void loop() {
    
    float temp_c = getTemperature();
    
    float speed_of_sound_cm_us = (331.3f + (0.606f * temp_c)) * 100.0f / 1000000.0f;
    
    float ping_time = getRawPingMicroseconds();
    float raw_depth = (ping_time / 2.0f) * speed_of_sound_cm_us;

    
    if (last_raw_depth != -1.0f) {
        if (abs(raw_depth - last_raw_depth) > MAX_PHYSICAL_CHANGE) {
            Serial.println("GHOST READING BLOCKED. Sensor glitch ignored.");
            delay(1000);
            return; // Skip this cycle entirely
        }
    }
    last_raw_depth = raw_depth;

    
    if (smoothed_depth == -1.0f) {
        smoothed_depth = raw_depth;
        for (int i = 0; i < WINDOW_SIZE; i++) {
            depth_buffer[i] = smoothed_depth;
        }
        Serial.println("Buffer filled. Entering calibration phase...");
    } else {
        smoothed_depth = (alpha * raw_depth) + ((1.0f - alpha) * smoothed_depth);
    }

    
    float oldest_depth = depth_buffer[head];
    float rate_of_change = smoothed_depth - oldest_depth;

    depth_buffer[head] = smoothed_depth;
    head = (head + 1) % WINDOW_SIZE;

    
    if (!is_calibrated) {
        w_count++;
        float delta = rate_of_change - w_mean;
        w_mean += delta / w_count;
        float delta2 = rate_of_change - w_mean;
        w_M2 += delta * delta2;

        if (w_count % 50 == 0) {
            Serial.print("Calibrating... "); 
            Serial.print((w_count * 100) / CALIBRATION_SAMPLES); 
            Serial.println("%");
        }

        if (w_count >= CALIBRATION_SAMPLES) {
            float variance = w_M2 / w_count;
            float std_dev = sqrt(variance);
            
        
            dynamic_threshold = w_mean - (3.0f * std_dev);
            is_calibrated = true;
            
            Serial.println("=== CALIBRATION COMPLETE ===");
            Serial.print("Baseline Mean: "); Serial.println(w_mean);
            Serial.print("Std Deviation: "); Serial.println(std_dev);
            Serial.print("Trigger Threshold: "); Serial.println(dynamic_threshold);
        }
    } 
        else {
        Serial.print("Rate: "); Serial.print(rate_of_change);
        Serial.print(" | Threshold: "); Serial.println(dynamic_threshold);

        if (rate_of_change < dynamic_threshold) {
            triggerLeakAlarm();
        }
    }

    delay(1000);
}

void triggerLeakAlarm() {
    Serial.println("!!! ANOMALY DETECTED: STATISTICAL THRESHOLD BREACHED !!!");
    
}