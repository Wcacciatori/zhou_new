#ifndef __CAMERA_H
#define __CAMERA_H
#include "main.h"

void camera_refresh(void);
uint8_t camera_send_frame_over_wifi(uint16_t frame_id);

#endif
