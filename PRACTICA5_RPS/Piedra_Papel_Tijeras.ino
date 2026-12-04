#include <KatiaPVF-project-1_inferencing.h>
#include "edge-impulse-sdk/dsp/image/image.hpp"
#include "esp_camera.h"

#define PWDN_GPIO_NUM     -1
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM     15
#define SIOD_GPIO_NUM      4
#define SIOC_GPIO_NUM      5

#define Y2_GPIO_NUM       11
#define Y3_GPIO_NUM        9
#define Y4_GPIO_NUM        8
#define Y5_GPIO_NUM       10
#define Y6_GPIO_NUM       12
#define Y7_GPIO_NUM       18
#define Y8_GPIO_NUM       17
#define Y9_GPIO_NUM       16

#define VSYNC_GPIO_NUM     6
#define HREF_GPIO_NUM      7
#define PCLK_GPIO_NUM     13

#define EI_CAMERA_RAW_FRAME_BUFFER_COLS   160
#define EI_CAMERA_RAW_FRAME_BUFFER_ROWS   120
#define EI_CAMERA_FRAME_BYTE_SIZE         3

const unsigned long INFERENCE_INTERVAL_MS = 1000;
unsigned long lastInferenceTime = 0;

static bool is_initialised = false;
uint8_t *snapshot_buf = nullptr;

static camera_config_t camera_config = {
    .pin_pwdn = PWDN_GPIO_NUM,
    .pin_reset = RESET_GPIO_NUM,
    .pin_xclk = XCLK_GPIO_NUM,
    .pin_sscb_sda = SIOD_GPIO_NUM,
    .pin_sscb_scl = SIOC_GPIO_NUM,
    .pin_d7 = Y9_GPIO_NUM,
    .pin_d6 = Y8_GPIO_NUM,
    .pin_d5 = Y7_GPIO_NUM,
    .pin_d4 = Y6_GPIO_NUM,
    .pin_d3 = Y5_GPIO_NUM,
    .pin_d2 = Y4_GPIO_NUM,
    .pin_d1 = Y3_GPIO_NUM,
    .pin_d0 = Y2_GPIO_NUM,
    .pin_vsync = VSYNC_GPIO_NUM,
    .pin_href = HREF_GPIO_NUM,
    .pin_pclk = PCLK_GPIO_NUM,
    .xclk_freq_hz = 10000000,
    .ledc_timer = LEDC_TIMER_0,
    .ledc_channel = LEDC_CHANNEL_0,
    .pixel_format = PIXFORMAT_JPEG,
    .frame_size = FRAMESIZE_QQVGA,
    .jpeg_quality = 14,
    .fb_count = 1,
    .fb_location = CAMERA_FB_IN_PSRAM,
    .grab_mode = CAMERA_GRAB_WHEN_EMPTY,
};

bool ei_camera_init(void) {
    if (is_initialised) return true;
    if (esp_camera_init(&camera_config) != ESP_OK) return false;

    sensor_t *s = esp_camera_sensor_get();
    if (s != nullptr) {
        s->set_hmirror(s, 1);
        s->set_vflip(s, 0);
        s->set_brightness(s, 1);
        s->set_saturation(s, 0);
        s->set_ae_level(s, -3);
    }
    is_initialised = true;
    return true;
}

static int ei_camera_get_data(size_t offset, size_t length, float *out_ptr) {
    size_t pixel_ix = offset * 3;
    size_t out_ptr_ix = 0;
    while (length--) {
        out_ptr[out_ptr_ix++] = (snapshot_buf[pixel_ix + 2] << 16) +
                                (snapshot_buf[pixel_ix + 1] << 8) +
                                snapshot_buf[pixel_ix];
        pixel_ix += 3;
    }
    return 0;
}

bool ei_camera_capture(uint32_t img_width, uint32_t img_height, uint8_t *out_buf) {
    if (!is_initialised) return false;
    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb) return false;

    bool ok = fmt2rgb888(fb->buf, fb->len, PIXFORMAT_JPEG, snapshot_buf);
    esp_camera_fb_return(fb);
    if (!ok) return false;

    if (img_width != EI_CAMERA_RAW_FRAME_BUFFER_COLS ||
        img_height != EI_CAMERA_RAW_FRAME_BUFFER_ROWS) {
        ei::image::processing::crop_and_interpolate_rgb888(
            out_buf,
            EI_CAMERA_RAW_FRAME_BUFFER_COLS,
            EI_CAMERA_RAW_FRAME_BUFFER_ROWS,
            out_buf,
            img_width,
            img_height);
    }
    return true;
}

void setup() {
    Serial.begin(115200);
    delay(1500);
    Serial.println(ei_camera_init() ? "Camara OK" : "Error Camara");
    lastInferenceTime = millis() - INFERENCE_INTERVAL_MS;
}

void loop() {
    if (millis() - lastInferenceTime < INFERENCE_INTERVAL_MS) {
        delay(20);
        return;
    }
    lastInferenceTime = millis();

    size_t buf_size = EI_CAMERA_RAW_FRAME_BUFFER_COLS *
                      EI_CAMERA_RAW_FRAME_BUFFER_ROWS *
                      EI_CAMERA_FRAME_BYTE_SIZE;
    snapshot_buf = psramFound() ? (uint8_t*)ps_malloc(buf_size)
                                : (uint8_t*)malloc(buf_size);
    if (!snapshot_buf) {
        ei_printf("Sin memoria para buffer\r\n");
        return;
    }

    ei::signal_t signal;
    signal.total_length = EI_CLASSIFIER_INPUT_WIDTH * EI_CLASSIFIER_INPUT_HEIGHT;
    signal.get_data = &ei_camera_get_data;

    if (ei_camera_capture(EI_CLASSIFIER_INPUT_WIDTH, EI_CLASSIFIER_INPUT_HEIGHT, snapshot_buf)) {
        ei_impulse_result_t result = {0};
        if (run_classifier(&signal, &result, false) == EI_IMPULSE_OK) {
            ei_printf("DSP: %d ms | Cls: %d ms | PSRAM libre: %u\r\n",
                      result.timing.dsp, result.timing.classification, ESP.getFreePsram());
#if EI_CLASSIFIER_OBJECT_DETECTION == 1
            for (uint32_t i = 0; i < result.bounding_boxes_count; i++) {
                auto bb = result.bounding_boxes[i];
                if (bb.value > 0) {
                    ei_printf("  %s (%.2f) [%u, %u, %u, %u]\r\n",
                              bb.label, bb.value, bb.x, bb.y, bb.width, bb.height);
                }
            }
#else
            for (uint16_t i = 0; i < EI_CLASSIFIER_LABEL_COUNT; i++) {
                ei_printf("  %s: %.4f\r\n",
                          ei_classifier_inferencing_categories[i],
                          result.classification[i].value);
            }
#endif
        }
    }

    free(snapshot_buf);
    snapshot_buf = nullptr;
}