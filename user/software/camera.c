#include "main.h"

//读取图像数据并转发到串口
extern uint8_t ov_sta;
void camera_refresh(void)
{ 
    uint32_t i;
    uint16_t pixel_low,pixel_high; // 像素

    if(ov_sta){
        OV7670_ReadReset();
        Serial_Printf("%c", 0x01);			//山外调试助手帧头
		Serial_Printf("%c", 0xFE);
        for(i=0;i<320*240;i++){
            pixel_low = OV7670_DATA_Read();
            pixel_high= OV7670_DATA_Read();
            Serial_SendByte(pixel_low);
            Serial_SendByte(pixel_high);
        }
        ov_sta = 0;
        Serial_Printf("%c", 0xFE);
        Serial_Printf("%c", 0x01);			//山外调试助手帧尾
        
    }

}