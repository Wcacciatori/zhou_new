#include "main.h"
#include "ov7670.h"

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