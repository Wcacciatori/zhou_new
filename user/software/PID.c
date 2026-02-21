#include "main.h"
#include <math.h> 
/*
步骤：
	1.解析接收机数据，把四个通道的数据转化为期望的角度和油门大小
	2.设计每个角的PID控制器
	3.参数设计？？
	4.定义PID控制结构体
	
	
	11.20 roll pitch 接收机信号转为期望角度done
				todo：yaw pid控制器需要重新考虑，好像不用串级，单级就行了,DONE
				TODO:检测pwmout按理来说应该输出越来越多才对
	11.28 问题：遥控器关闭时依然旋转。油门输入输出异常：摇杆在中间时电机不转，摇杆在两边时转的猛烈
	有个问题：积分是否要清零？还是加个上限？
*/

const float INT_MAX = 50.0f;      // 积分限幅

#define dT 0.002

#define pid_version 1 //1是新版本，0是旧版本
#define ERROR_THRESHOLD 0.5
extern gyro gyroData;
extern volatile float yaw,pitch,roll;
float w_yaw_Exp,pitch_Exp,roll_Exp;
extern uint16_t pwm_IN[4];// 1-roll 2-pitch 3-acc 4-yaw
extern uint16_t Receicer_lock;
extern uint8_t pwm_signal_valid[4];

uint16_t pwm_OUT[4]={0};

float limit(float data, float max, float min);

static float filtered_differential = 0.0f; // 上一次滤波后的微分值
const float alpha = 0.5f;                  // 滤波系数，可根据实际情况调整，越大则越相信当前值

//ExpAngle exp_angle;
//uint16_t Speed;//限幅后的油门


//赋初值
#if  pid_version == 0
PIDController YawController;
PIDController PitchController;
PIDController RollController;
void initializePIDControllers() {
    // PID控制器初始化_out
    YawController.P_out = 1.0f;
    YawController.I_out = 0.1f;
    YawController.D_out = 0.01f;
    YawController.deltU_out = 0.0f;
    YawController.Err_out = 0.0f;
    YawController.lastErr_out = 0.00f;
		YawController.L_lastErr_out = 0.00f;
		YawController.expW = 0.0f;
		YawController.U = 0.0f;

    PitchController.P_out = 1.0f;
    PitchController.I_out = 0.1f;
    PitchController.D_out = 0.01f;
    PitchController.deltU_out = 0.0f;
    PitchController.Err_out = 0.0f;
    PitchController.lastErr_out = 0.00f;
		PitchController.L_lastErr_out = 0.00f;
		PitchController.expW = 0.0f;
		PitchController.U = 0.0f;
	
    RollController.P_out = 5.0f;
    RollController.I_out = 0.0f;
    RollController.D_out = 0.0f;
    RollController.deltU_out = 0.0f;
    RollController.Err_out = 0.0f;
    RollController.lastErr_out = 0.00f;
		RollController.L_lastErr_out = 0.00f;
		RollController.expW = 0.0f;
		RollController.U = 0.0f;
		
		// PID控制器初始化_in
    YawController.P_in = 1.0f;
    YawController.I_in = 0.1f;
    YawController.D_in = 0.01f;
    YawController.deltU_in = 0.0f;
    YawController.Err_in = 0.0f;
    YawController.lastErr_in = 0.00f;
		YawController.L_lastErr_in = 0.00f;

    PitchController.P_in = 1.0f;
    PitchController.I_in = 0.1f;
    PitchController.D_in = 0.01f;
    PitchController.deltU_in = 0.0f;
    PitchController.Err_in = 0.0f;
    PitchController.lastErr_in = 0.00f;
		PitchController.L_lastErr_in = 0.00f;

    RollController.P_in = 1.0f;
    RollController.I_in = 0.0f;
    RollController.D_in = 0.00f;
    RollController.deltU_in = 0.0f;
    RollController.Err_in = 0.0f;
    RollController.lastErr_in = 0.00f;
		RollController.L_lastErr_in = 0.00f;
}

///控制器串级
float RollPID_Contral(float exp_Roll, float now_Roll, float now_wRoll, PIDController *RollController){
	float A,B,C;//外环参数
	float D,E,F;//内环参数
	
	A = RollController->P_out+RollController->I_out+RollController->D_out;
	B = -RollController->P_out-2*RollController->D_out;
	C = RollController->D_out;
	
	RollController->L_lastErr_out = RollController->lastErr_out;
	RollController->lastErr_out = RollController->Err_out;
	RollController->Err_out = exp_Roll - now_Roll;
	RollController->deltU_out = A*RollController->Err_out+B*RollController->lastErr_out+C*RollController->L_lastErr_out;
	
	RollController->expW = limit(RollController->expW += RollController->deltU_out, 1000, -1000);
	
	D = RollController->P_in+RollController->I_in+RollController->D_in;
	E = -RollController->P_in-2*RollController->D_in;
	F = RollController->D_in;
	
	RollController->L_lastErr_in = RollController->lastErr_in;
	RollController->lastErr_in = RollController->Err_in;
	RollController->Err_in = RollController->expW - now_wRoll;
	RollController->deltU_in = D*RollController->Err_in + E*RollController->lastErr_in + F*RollController->L_lastErr_in;
	
}

////控制器串级
//float RollPID_Contral(float exp_Roll, float now_Roll, float now_wRoll, PIDController *RollController){
//	float A,B,C;//外环参数
//	float D,E,F;//内环参数
//	float integral_in,integral_out;
//	float differential_in, differential_out;
//	
//	//计算外环误差
//	RollController->Err_out = exp_Roll - now_Roll;
//	
//	//计算外环积分项
//	integral_out += RollController->Err_out*dT;
//	
//	//计算外环微分项
//	differential_out = (RollController->Err_out - RollController->lastErr_out)/dT;
//	
//	//计算外环输出
//	RollController->deltU_out = RollController->P_out*RollController->Err_out + RollController->I_out*integral_out + RollController->D_out*differential_out;
//	
//	//计算内环误差
//	RollController->Err_in = RollController->deltU_out - now_wRoll;
//	
//	//计算内环积分项
//	//integral_in +=
//}

float PitchPID_Contral(float exp_Pitch, float now_Pitch, float now_wPitch, PIDController *PitchController){
	float A,B,C;//外环参数
	float D,E,F;//内环参数
	
	
	A = PitchController->P_out+PitchController->I_out+PitchController->D_out;
	B = -PitchController->P_out-2*PitchController->D_out;
	C = PitchController->D_out;
	
	PitchController->L_lastErr_out = PitchController->lastErr_out;
	PitchController->lastErr_out = PitchController->Err_out;
	PitchController->Err_out = exp_Pitch - now_Pitch;
	PitchController->deltU_out = A*PitchController->Err_out+B*PitchController->lastErr_out+C*PitchController->L_lastErr_out;
	
	PitchController->expW = limit(PitchController->expW += PitchController->deltU_out, 1000, -1000);
	
	D = PitchController->P_in+PitchController->I_in+PitchController->D_in;
	E = -PitchController->P_in-2*PitchController->D_in;
	F = PitchController->D_in;
	
	PitchController->L_lastErr_in = PitchController->lastErr_in;
	PitchController->lastErr_in = PitchController->Err_in;
	PitchController->Err_in = PitchController->expW - now_wPitch;
	PitchController->deltU_in = D*PitchController->Err_in + E*PitchController->lastErr_in + F*PitchController->L_lastErr_in;
	
}

//单级就行
float YawPID_Contral(float exp_wYaw, float now_Yaw, float now_wYaw, PIDController *YawController){

	float D,E,F;//内环参数
	
	YawController->expW = exp_wYaw;
	
	D = YawController->P_in+YawController->I_in+YawController->D_in;
	E = -YawController->P_in-2*YawController->D_in;
	F = YawController->D_in;
	
	
	
	YawController->L_lastErr_in = YawController->lastErr_in;
	YawController->lastErr_in = YawController->Err_in;
	YawController->Err_in = YawController->expW - now_wYaw;
	YawController->deltU_in = D*YawController->Err_in+E*YawController->lastErr_in+F*YawController->L_lastErr_in;
	
}

#else
//新策略
PIDController_New YawController;
PIDController_New PitchController_in;
PIDController_New RollController_in;

PIDController_New PitchController_out;
PIDController_New RollController_out;
void initializePIDControllers(){
	YawController.Kp=0.0f;
	YawController.Ki=0.0f;
	YawController.Kd=0.0f;
	YawController.integral=0;
	YawController.differential=0;
	YawController.exp_value=0;
	YawController.lastErr=0;
	YawController.U=0;
	
	PitchController_out.Kp=0.5f;
	PitchController_out.Ki=0.0f;
	PitchController_out.Kd=0.0f;
	PitchController_out.integral=0;
	PitchController_out.differential=0;
	PitchController_out.exp_value=0;
	PitchController_out.lastErr=0;
	PitchController_out.U=0;

	RollController_out.Kp=0.5f;
	RollController_out.Ki=0.1f;
	RollController_out.Kd=0.0f;
	RollController_out.integral=0;
	RollController_out.differential=0;
	RollController_out.exp_value=0;
	RollController_out.lastErr=0;
	RollController_out.U=0;
	
	PitchController_in.Kp=3.0f;
	PitchController_in.Ki=0.0f;
	PitchController_in.Kd=0.0f;
	PitchController_in.integral=0;
	PitchController_in.differential=0;
	PitchController_in.exp_value=0;
	PitchController_in.lastErr=0;
	PitchController_in.U=0;

	RollController_in.Kp=4.7f;
	RollController_in.Ki=0.8f;
	RollController_in.Kd=15.0f;
	RollController_in.integral=0;
	RollController_in.differential=0;
	RollController_in.exp_value=0;
	RollController_in.lastErr=0;
	RollController_in.U=0;
}
void PID_Contral_out(float exp_value, float test_value, float diff, PIDController_New *PIDController){
	float err;

	//计算误差
	err = exp_value - test_value;
	
	//计算积分
	PIDController->integral +=  PIDController->Ki * err * dT;
	PIDController->integral = limit(PIDController->integral, INT_MAX, -INT_MAX);
	// if (fabs(err) < ERROR_THRESHOLD) {
	// 	PIDController->integral = 0.0f; // 清除积分项
	// }
	//计算微分
	PIDController->differential = -diff;
	
	// 对微分项进行低通滤波
	filtered_differential = alpha * PIDController->differential + (1 - alpha) * filtered_differential;

	//计算结果
	PIDController->U = PIDController->Kp * err + PIDController->integral + PIDController->Kd * filtered_differential;

	//存储err
	PIDController->lastErr = err;
}

void PID_Contral_in(float exp_value, float test_value, PIDController_New *PIDController){
	float err;

	//计算误差
	err = exp_value - test_value;
	
	//计算积分
	PIDController->integral += PIDController->Ki * err * dT;
	PIDController->integral = limit(PIDController->integral, INT_MAX, -INT_MAX);

	//计算微分
	PIDController->differential = err - PIDController->lastErr;
	
	// 对微分项进行低通滤波
	filtered_differential = alpha * PIDController->differential + (1 - alpha) * filtered_differential;

	//计算结果
	PIDController->U = PIDController->Kp * err + PIDController->integral + PIDController->Kd * filtered_differential;

	//存储err
	PIDController->lastErr = err;
}


#endif
float limit(float data, float max, float min){

	if(data > min && data < max){
		return data;
	}else if(data > max){
		return max;
	}else{
		return min;
	}
}


/*
IN:接收机4个pwm
out：三个控制器的ExpAngle

*/
void ExpAngleByReceiver(uint16_t pwm_IN[4]){
	/*
		横滚-右左右	- pwm[0]
		俯仰-右上下 - pwm[1]
		油门-左上下 - pwm[2]
		偏航-左左右 - pwm[3]
	*/
	pitch_Exp = limit((pwm_IN[1]-1500)*0.03f, 15, -15);
	roll_Exp 	= limit((pwm_IN[0]-1500)*0.03f, 15, -15);
	w_yaw_Exp = limit((pwm_IN[3]-1500)*0.10f, 50, -50);

}
/*
in：三个控制器
out：motor[4]四个电机输出

*/

float PID_Contral(){
	OS_CPU_SR  cpu_sr = 0u;
	int acc;//油门
	
	OS_ENTER_CRITICAL();
	//期望值还没计算,需要通过receiver来计算,done
	ExpAngleByReceiver(pwm_IN);

	// 检查油门信号是否有效
	if(!pwm_signal_valid[2] || pwm_IN[2] < 1000) {
		acc = 1000;  // 无信号时设为最小值
	} else {
		acc = limit(pwm_IN[2], 2000, 1000);
	}
	//OS_EXIT_CRITICAL();
#if pid_version == 0
	RollPID_Contral(roll_Exp, roll, gyroData.x, &RollController);
	PitchPID_Contral(pitch_Exp, pitch, gyroData.y, &PitchController);
	YawPID_Contral(w_yaw_Exp, yaw, gyroData.z, &YawController);
		
	RollController.U 	= limit(RollController.U 	+= RollController.deltU_in, 500, -500);
	PitchController.U = limit(PitchController.U += PitchController.deltU_in, 500, -500);
	YawController.U   = limit(YawController.U 	+= YawController.deltU_in, 500, -500);
#else
	//roll角内外环:外环角度，内环角速度。调整策略是先调内环，在适度调整一下外环pi。
	//达到起飞油门后再开始pid
	if(acc>1200){
		PID_Contral_out(roll_Exp,roll, gyroData.x, &RollController_out);
		PID_Contral_in(RollController_out.U,gyroData.x, &RollController_in);	
		
		//pitch角内外环
		PID_Contral_out(pitch_Exp,pitch,gyroData.y,&PitchController_out);
		PID_Contral_in(PitchController_out.U,gyroData.y, &PitchController_in);	
		
		//yaw角
		PID_Contral_in(w_yaw_Exp,gyroData.z,&YawController);
	}
	
#endif
	
	//OS_ENTER_CRITICAL();
	if(pwm_IN[2]>1030)//大于1030说明遥控器打开
		if(acc>1200){
// +  RollController_in.U
// -  RollController_in.U
// +  RollController_in.U
// -  RollController_in.U
			pwm_OUT[0] = limit(acc  - PitchController_in.U + YawController.U, 2000, 1000);
			pwm_OUT[1] = limit(acc  - PitchController_in.U - YawController.U, 2000, 1000);
			pwm_OUT[2] = limit(acc  + PitchController_in.U - YawController.U, 2000, 1000);
			pwm_OUT[3] = limit(acc  + PitchController_in.U + YawController.U, 2000, 1000);
		}else{ //保证飞机正常起飞
			pwm_OUT[0] = acc; 
			pwm_OUT[1] = acc; 
			pwm_OUT[2] = acc; 
			pwm_OUT[3] = acc; 
		}
	else {//小于1030遥控器关闭或油门太小 各个输出归零,同时重置控制器(主要是积分项)
		pwm_OUT[0] =1000;
		pwm_OUT[1] =1000;
		pwm_OUT[2] =1000;
		pwm_OUT[3] =1000;
		initializePIDControllers();

	}
	OS_EXIT_CRITICAL();

}
//其他todo的： 积分限度？？  起飞保护（加锁）？？  遥控器关闭依然转动？？