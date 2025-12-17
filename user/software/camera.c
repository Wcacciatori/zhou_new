#include "main.h"
#include "ov7670.h"
#include "Serial.h"

//读取图像数据并转发到串口
extern uint8_t ov_sta;
void camera_refresh(void)
{ 
    uint32_t i;
    uint16_t pixel_low,pixel_high; // 像素

    if(ov_sta){
        OV7670_ReadReset();
        OV7670_CS_Set(0); //低电平使能fifo输出

        Serial_SendByte( 0x01);			//山外调试助手帧头
		Serial_SendByte( 0xFE);
        for(i=0;i<320*240;i++){
            OV7670_RCK_Set(0);
            pixel_low = OV7670_DATA_Read();
            OV7670_RCK_Set(1);

            OV7670_RCK_Set(0);
            pixel_high= OV7670_DATA_Read();
            OV7670_RCK_Set(1);

            Serial_SendByte(pixel_low);
            Serial_SendByte(pixel_high);
        }
        ov_sta = 0;
        Serial_SendByte( 0xFE);
        Serial_SendByte( 0x01);			//山外调试助手帧尾
        
    }

}


/* 通过 WiFi(TCP) 分片发送一帧 QVGA RGB565 数据 */
uint8_t camera_send_frame_over_wifi(uint16_t frame_id)
{
    uint32_t remaining = 320 * 240 * 2; // QVGA, RGB565
    uint16_t chunk_idx = 0;
    uint8_t  status    = 0;
    uint16_t chunk_count = (320 * 240 * 2 + WIFI_CHUNK_PAYLOAD - 1) / WIFI_CHUNK_PAYLOAD;

    if (ov_sta == 0)
    {
        return 1; // 没有新帧
    }

    Serial_Printf("Frame %d: Total size %d bytes, will send in %d chunks\r\n", 
                  frame_id, 320 * 240 * 2, chunk_count);

    /* 读指针复位，冻结 FIFO 输出 */
    OV7670_ReadReset();
    OV7670_CS_Set(0);
    OV7670_WREN_Set(0);

    while (remaining)
    {
        uint16_t payload_len = remaining > WIFI_CHUNK_PAYLOAD ? WIFI_CHUNK_PAYLOAD : remaining;
        uint16_t header_len  = 11;
        uint8_t  packet[WIFI_CHUNK_PAYLOAD + 16];
        uint8_t  checksum = 0;

        /* 帧头 */
        packet[0]  = 0xAA;
        packet[1]  = 0x55;
        packet[2]  = 0x01;                 // 类型：图像分片
        packet[3]  = (frame_id >> 8) & 0xFF;
        packet[4]  = frame_id & 0xFF;
        packet[5]  = (chunk_idx >> 8) & 0xFF;
        packet[6]  = chunk_idx & 0xFF;
        packet[7]  = (chunk_count >> 8) & 0xFF;
        packet[8]  = chunk_count & 0xFF;
        packet[9]  = (payload_len >> 8) & 0xFF;
        packet[10] = payload_len & 0xFF;

        /* 读取 FIFO -> payload */
        for (uint16_t i = 0; i < payload_len; i++)
        {
            OV7670_RCK_Set(0);
            packet[header_len + i] = OV7670_DATA_Read();
            OV7670_RCK_Set(1);
        }

        /* 校验：从类型开始到 payload 末尾求和 */
        for (uint16_t i = 2; i < header_len + payload_len; i++)
        {
            checksum += packet[i];
        }
        packet[header_len + payload_len] = checksum;

        Serial_Printf("Chunk %d/%d: Sending %d bytes payload\r\n", 
                      chunk_idx + 1, chunk_count, payload_len);

        if (Wifi_TCP_Send(packet, header_len + payload_len + 1, 3000) != 0)
        {
            Serial_Printf("ERROR: Chunk %d/%d transmission failed\r\n", chunk_idx + 1, chunk_count);
            status = 2;
            break;
        }

        remaining -= payload_len;
        chunk_idx++;
    }

    OV7670_WREN_Set(1);
    OV7670_CS_Set(1);
    ov_sta = 0;
    
    if (status == 0) {
        Serial_Printf("Frame %d: All %d chunks sent successfully\r\n", frame_id, chunk_count);
    }
    
    return status;
}
