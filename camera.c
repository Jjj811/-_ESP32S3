#include "camera.h"
#include "esp_camera.h"
#include "esp_log.h"
#include "udp_stream.h"

#define TAG "CAM"

#define PWDN_GPIO_NUM    -1
#define RESET_GPIO_NUM   -1
#define XCLK_GPIO_NUM     7
#define PCLK_GPIO_NUM    10
#define VSYNC_GPIO_NUM    9
#define HREF_GPIO_NUM     8
#define D0_GPIO_NUM      11
#define D1_GPIO_NUM      12
#define D2_GPIO_NUM      13
#define D3_GPIO_NUM      14
#define D4_GPIO_NUM      15
#define D5_GPIO_NUM      16
#define D6_GPIO_NUM      17
#define D7_GPIO_NUM      18
#define SIOD_GPIO_NUM     4
#define SIOC_GPIO_NUM     5

esp_err_t camera_init(void)
{
    camera_config_t config = {
        .pin_pwdn = PWDN_GPIO_NUM,
        .pin_reset = RESET_GPIO_NUM,
        .pin_xclk = XCLK_GPIO_NUM,
        .pin_sscb_sda = SIOD_GPIO_NUM,
        .pin_sscb_scl = SIOC_GPIO_NUM,
        .pin_d7 = D7_GPIO_NUM,
        .pin_d6 = D6_GPIO_NUM,
        .pin_d5 = D5_GPIO_NUM,
        .pin_d4 = D4_GPIO_NUM,
        .pin_d3 = D3_GPIO_NUM,
        .pin_d2 = D2_GPIO_NUM,
        .pin_d1 = D1_GPIO_NUM,
        .pin_d0 = D0_GPIO_NUM,
        .pin_vsync = VSYNC_GPIO_NUM,
        .pin_href = HREF_GPIO_NUM,
        .pin_pclk = PCLK_GPIO_NUM,

        .xclk_freq_hz = 24000000,   // 超频 → 更流畅
        .ledc_timer = LEDC_TIMER_0,
        .ledc_channel = LEDC_CHANNEL_0,
        .pixel_format = PIXFORMAT_JPEG,
        .frame_size = FRAMESIZE_VGA, // 640x480 画质/流畅平衡
        .jpeg_quality = 8,          // 画质拉满
        .fb_count = 2,              // 双缓冲 → CPU 最优
        .fb_location = CAMERA_FB_IN_PSRAM,
    };

    esp_err_t err = esp_camera_init(&config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "camera init failed");
        return err;
    }

    sensor_t *s = esp_camera_sensor_get();
    s->set_framesize(s, FRAMESIZE_VGA);
    s->set_quality(s, 8);
    s->set_brightness(s, 1);
    s->set_contrast(s, 1);
    s->set_saturation(s, 1);

    ESP_LOGI(TAG, "Camera init OK → 24MHz, VGA, 30fps");
    return ESP_OK;
}

static void cam_task(void *arg)
{
    size_t sent = 0;
    while (1)
    {
        camera_fb_t *fb = esp_camera_fb_get();
        if (!fb) continue;

        udp_send_frame(fb->buf, fb->len);
        esp_camera_fb_return(fb);

        // 无延迟 30fps
        esp_rom_delay_us(32000);
    }
}

void camera_start_stream(void)
{
    // 核心1 + 高优先级 → 最流畅
    xTaskCreatePinnedToCore(cam_task, "cam", 8192, NULL, 25, NULL, 1);
}