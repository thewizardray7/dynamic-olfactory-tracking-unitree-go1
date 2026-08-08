/* Edge Impulse real-time gas classification for ESP32 / FireBeetle
 * Reads 4 analog gas sensors directly from Gravity IO analog ports.
 * Model exported library: new_inferencing
 * EI axes order from your model: ETOH + Odor + CH4 + VOC
 */

#include <new_inferencing.h>

// ===== Sensor pin mapping =====
// IMPORTANT: Keep this order the same as your Edge Impulse training axes:
// ETOH + Odor + CH4 + VOC
const int ETOH_PIN = A0;
const int ODOR_PIN = A1;
const int CH4_PIN  = A2;
const int VOC_PIN  = A3;

// Edge Impulse input buffer. Your uploaded model expects 4 values.
static float features[EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE];

int raw_feature_get_data(size_t offset, size_t length, float *out_ptr) {
    memcpy(out_ptr, features + offset, length * sizeof(float));
    return 0;
}

void print_inference_result(ei_impulse_result_t result) {
    ei_printf("Timing: DSP %d ms, inference %d ms, anomaly %d ms\r\n",
              result.timing.dsp,
              result.timing.classification,
              result.timing.anomaly);

    ei_printf("Predictions:\r\n");

    float best_value = 0.0f;
    uint16_t best_index = 0;

    for (uint16_t i = 0; i < EI_CLASSIFIER_LABEL_COUNT; i++) {
        float value = result.classification[i].value;
        ei_printf("  %s: %.5f\r\n", ei_classifier_inferencing_categories[i], value);

        if (value > best_value) {
            best_value = value;
            best_index = i;
        }
    }

    ei_printf("Final prediction: %s, confidence: %.5f\r\n",
              ei_classifier_inferencing_categories[best_index], best_value);
}

void setup() {
    Serial.begin(115200);
    while (!Serial);

    Serial.println("Edge Impulse Real-time Gas Classification");
    Serial.println("Axes order: ETOH,Odor,CH4,VOC");

#if defined(ESP32)
    analogReadResolution(12);  // ESP32 raw ADC: 0~4095

    analogSetPinAttenuation(ETOH_PIN, ADC_11db);
    analogSetPinAttenuation(ODOR_PIN, ADC_11db);
    analogSetPinAttenuation(CH4_PIN,  ADC_11db);
    analogSetPinAttenuation(VOC_PIN,  ADC_11db);
#endif

    Serial.println("ETOH,Odor,CH4,VOC");
}

void loop() {
    // Read raw ADC values only. No averaging, no voltage conversion, no filtering.
    int etoh_raw = analogRead(ETOH_PIN);
    int odor_raw = analogRead(ODOR_PIN);
    int ch4_raw  = analogRead(CH4_PIN);
    int voc_raw  = analogRead(VOC_PIN);

    // Fill Edge Impulse features in the exact model axis order:
    // ETOH + Odor + CH4 + VOC
    features[0] = (float)etoh_raw;
    features[1] = (float)odor_raw;
    features[2] = (float)ch4_raw;
    features[3] = (float)voc_raw;

    // Print original raw sensor values as CSV.
    Serial.print(etoh_raw);
    Serial.print(",");
    Serial.print(odor_raw);
    Serial.print(",");
    Serial.print(ch4_raw);
    Serial.print(",");
    Serial.println(voc_raw);

    signal_t signal;
    signal.total_length = EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE;
    signal.get_data = &raw_feature_get_data;

    ei_impulse_result_t result = { 0 };
    EI_IMPULSE_ERROR res = run_classifier(&signal, &result, false);

    if (res != EI_IMPULSE_OK) {
        ei_printf("ERR: Failed to run classifier (%d)\r\n", res);
        delay(1000);
        return;
    }

    print_inference_result(result);
    Serial.println("--------------------------------");

    delay(1000); // 1 Hz classification rate
}