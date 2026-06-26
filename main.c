#include <stdio.h>

#include "wifi.h"
#include "camera.h"
#include "udp_stream.h"

void app_main(void)
{
    wifi_init_sta();
    udp_init();
    camera_init();
    camera_start_stream();
}