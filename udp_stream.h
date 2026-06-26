#ifndef UDP_STREAM_H
#define UDP_STREAM_H
#include <stdint.h>
#include <stddef.h>

void udp_init(void);
void udp_send_frame(const uint8_t* data, size_t len);

#endif