#include "common.h"
#include "main.h"

//ATK-ESP8266 WIFI AP测试 
//用于测试TCP/UDP连接 
//返回值:0,正常 
//其他,错误代码 
uint8_t atk_8266_wifiap_test(void) 
{ 
	uint8_t netpro=0;    //网络模式 
	uint8_t key; 
	uint8_t timex=0;  
	uint8_t ipbuf[16];     //IP缓存 
	uint8_t *p; 
	u16 t=999;    //加速第一次获取链接状态 
	uint8_t res=0; 
	u16 rlen=0; 
	uint8_t constate=0;             //连接状态 
	p=mymalloc(SRAMIN,32);       //申请32字节内存 
	
PRESTA:
	netpro=atk_8266_netpro_sel(50,30,(uint8_t*)ATK_ESP8266_CWMODE_TBL[1]);	//ѡ������ģʽ
	if(netpro&0X02)   //UDP
	{
				LCD_Clear(WHITE);
				POINT_COLOR=RED;
				Show_Str_Mid(0,30,"ATK-ESP WIFI-AP ����",16,240); 
				Show_Str(30,50,200,16,"��������ATK-ESPģ��,���Ե�...",12,0);
				if(atk_8266_ip_set("WIFI-AP Զ��UDP IP����",(uint8_t*)ATK_ESP8266_WORKMODE_TBL[netpro],(uint8_t*)portnum,ipbuf))goto PRESTA;	//IP����
				sprintf((char*)p,"AT+CIPSTART=\"UDP\",\"%s\",%s",ipbuf,(uint8_t*)portnum);    //����Ŀ��UDP������
				atk_8266_send_cmd("AT+CIPMUX=0","OK",100);  //������ģʽ
				LCD_Clear(WHITE);
				while(atk_8266_send_cmd(p,"OK",500));
			
	}
	else     //TCP
	{
		if(netpro&0X01)     //TCP Client    ͸��ģʽ����
		{
			LCD_Clear(WHITE);
			POINT_COLOR=RED;
			Show_Str_Mid(0,30,"ATK-ESP WIFI-AP ����",16,240); 
			Show_Str(30,50,200,16,"��������ATK-ESPģ��,���Ե�...",12,0);
			if(atk_8266_ip_set("WIFI-AP Զ��IP����",(uint8_t*)ATK_ESP8266_WORKMODE_TBL[netpro],(uint8_t*)portnum,ipbuf))goto PRESTA;	//IP����
			atk_8266_send_cmd("AT+CIPMUX=0","OK",20);   //0�������ӣ�1��������
			sprintf((char*)p,"AT+CIPSTART=\"TCP\",\"%s\",%s",ipbuf,(uint8_t*)portnum);    //����Ŀ��TCP������
			while(atk_8266_send_cmd(p,"OK",200))
			{
				LCD_Clear(WHITE);
				POINT_COLOR=RED;
				Show_Str_Mid(0,40,"WK_UP:������ѡ",16,240);
				Show_Str(30,80,200,12,"ATK-ESP ����TCPʧ��",12,0); //����ʧ��	 
				key=KEY_Scan(0);
				if(key==WKUP_PRES)goto PRESTA;
			}	
			atk_8266_send_cmd("AT+CIPMODE=1","OK",200);      //����ģʽΪ��͸��		
			}
			else					//TCP Server
			{
					LCD_Clear(WHITE);
					POINT_COLOR=RED;
					Show_Str_Mid(0,30,"ATK-ESP WIFI-AP ����",16,240); 
					Show_Str(30,50,200,16,"��������ATK-ESPģ��,���Ե�...",12,0);
					atk_8266_send_cmd("AT+CIPMUX=1","OK",20);   //0�������ӣ�1��������
					sprintf((char*)p,"AT+CIPSERVER=1,%s",(uint8_t*)portnum);
					atk_8266_send_cmd(p,"OK",20);     //����Serverģʽ���˿ں�Ϊ8086
			}
	}
			LCD_Clear(WHITE);
			POINT_COLOR=RED;
			Show_Str_Mid(0,30,"ATK-ESP WIFI-AP ����",16,240);
			Show_Str(30,50,200,16,"��������ATK-ESPģ��,���Ե�...",12,0);			
			LCD_Fill(30,50,239,50+12,WHITE);			//���֮ǰ����ʾ
			Show_Str(30,50,200,16,"����ATK-ESPģ��ɹ�!",12,0);
			delay_ms(200);
			Show_Str(30,50,200,16,"WK_UP:�˳�����  KEY0:��������",12,0);
			LCD_Fill(30,80,239,80+12,WHITE);
			atk_8266_get_wanip(ipbuf);//������ģʽ,��ȡWAN IP
			sprintf((char*)p,"IP��ַ:%s �˿�:%s",ipbuf,(uint8_t*)portnum);
			Show_Str(30,65,200,12,p,12,0);				//��ʾIP��ַ�Ͷ˿�	
			Show_Str(30,80,200,12,"״̬:",12,0); 		//����״̬
			Show_Str(120,80,200,12,"ģʽ:",12,0); 		//����״̬
			Show_Str(30,100,200,12,"��������:",12,0); 	//��������
			Show_Str(30,115,200,12,"��������:",12,0);	//��������
			atk_8266_wificonf_show(30,180,"�����豸����WIFI�ȵ�:",(uint8_t*)wifiap_ssid,(uint8_t*)wifiap_encryption,(uint8_t*)wifiap_password);
			POINT_COLOR=BLUE;
			Show_Str(120+30,80,200,12,(uint8_t*)ATK_ESP8266_WORKMODE_TBL[netpro],12,0); 		//����״̬
			USART3_RX_STA=0;
			while(1)
			{
				key=KEY_Scan(0);
				if(key==WKUP_PRES)			//WK_UP �˳�����		 
				{  
					res=0;
					atk_8266_quit_trans();	//�˳�͸��
					atk_8266_send_cmd("AT+CIPMODE=0","OK",20);   //�ر�͸��ģʽ
					break;												 
				}
				else if(key==KEY0_PRES)	//KEY0 �������� 
				{
				
					if((netpro==3)||(netpro==2))   //UDP
					{
						sprintf((char*)p,"ATK-8266%s����%02d\r\n",ATK_ESP8266_WORKMODE_TBL[netpro],t/10);//��������
						Show_Str(30+54,100,200,12,p,12,0);
						atk_8266_send_cmd("AT+CIPSEND=25","OK",200);  //����ָ�����ȵ�����
						delay_ms(200);
						atk_8266_send_data(p,"OK",100);  //����ָ�����ȵ�����
						timex=100;
					}
					else if((netpro==1))   //TCP Client
					{
						atk_8266_quit_trans();
						atk_8266_send_cmd("AT+CIPSEND","OK",20);       //��ʼ͸��
						sprintf((char*)p,"ATK-8266%s����%02d\r\n",ATK_ESP8266_WORKMODE_TBL[netpro],t/10);//��������
						Show_Str(30+54,100,200,12,p,12,0);
						u3_printf("%s",p);
						timex=100;
					}
					else    //TCP Server
					{
						sprintf((char*)p,"ATK-8266%s����%02d\r\n",ATK_ESP8266_WORKMODE_TBL[netpro],t/10);//��������
						Show_Str(30+54,100,200,12,p,12,0);
						atk_8266_send_cmd("AT+CIPSEND=0,25","OK",200);  //����ָ�����ȵ�����
						delay_ms(200);
						atk_8266_send_data(p,"OK",100);  //����ָ�����ȵ�����
						timex=100;
					}
				}
			
	if(timex)timex--;
	if(timex==1)LCD_Fill(30+54,100,239,112,WHITE);
	t++;
	delay_ms(5);
	if(USART3_RX_STA&0X8000)		//���յ�һ��������
	{ 
		rlen=USART3_RX_STA&0X7FFF;	//�õ����ν��յ������ݳ���
		USART3_RX_BUF[rlen]=0;		//���ӽ����� 
		printf("%s",USART3_RX_BUF);	//���͵�����   
		sprintf((char*)p,"�յ�%d�ֽ�,��������",rlen);//���յ����ֽ��� 
		LCD_Fill(30+54,115,239,130,WHITE);
		POINT_COLOR=BRED;
		Show_Str(30+54,115,156,12,p,12,0); 			//��ʾ���յ������ݳ���
		POINT_COLOR=BLUE;
		LCD_Fill(30,130,239,319,WHITE);
		Show_Str(30,130,180,190,USART3_RX_BUF,12,0);//��ʾ���յ�������  
		USART3_RX_STA=0;
		if(constate!='+')t=1000;		//״̬Ϊ��δ����,������������״̬
		else t=0;                   //״̬Ϊ�Ѿ�������,10����ټ��
	}  
	if(t==1000)//����10����û���յ��κ�����,��������ǲ��ǻ�����.
	{
		constate=atk_8266_consta_check();//�õ�����״̬
		if(constate=='+')Show_Str(30+30,80,200,12,"���ӳɹ�",12,0);  //����״̬
		else Show_Str(30+30,80,200,12,"����ʧ��",12,0); 	  	 
		t=0;
	}
	if((t%20)==0)LED0=!LED0;
	atk_8266_at_response(1);
}
	myfree(SRAMIN,p);		//�ͷ��ڴ� 
	return res;		
} 







