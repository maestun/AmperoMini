/*
 * 逐帧绘制开机动画并处理启动界面的状态切换。
 * Draws the startup animation frame by frame and handles the startup screen transition.
 */

#include "power_on_screen.h"

extern const unsigned char _acPower_ON[];
extern const U32           _acPower_ON_size;

GUI_GIF_IMAGE_INFO ImageInfo = { 0 };
GUI_GIF_INFO       GifInfo = { 0 };
int                XPos;
int                YPos;

int FrameCun = 0;

void GIF_Init(void)
{
	GUI_GIF_GetInfo((char *)_acPower_ON, _acPower_ON_size, &GifInfo);
	XPos = (800 - GifInfo.xSize)/2;
	YPos = (480 - GifInfo.ySize)/2;
}

static void DrawCustomSplashLabel(void)
{
	GUI_SetTextMode(GUI_TM_TRANS);
	GUI_SetFont(&GUI_Fontmp100ENCNRegular30);
	GUI_SetColor(0x00C8C8C8);
	GUI_DispStringHCenterAt("Custom Firmware " VERSIONS, 400, 415);
}

void GIF_Frame(void)
{ 
	if (FrameCun < GifInfo.NumImages)
	{
		GUI_GIF_DrawSub((char *)_acPower_ON, _acPower_ON_size, XPos, YPos, FrameCun);
		if (FrameCun == 0)
		{
			DrawCustomSplashLabel();
		}

		GUI_GIF_GetImageInfo((char *)_acPower_ON, _acPower_ON_size, &ImageInfo, FrameCun);
		GUI_Delay(ImageInfo.Delay ? ImageInfo.Delay * 8 : 80);

		FrameCun++;
	} 
}

void PowerOn1ms(void)
{
}

void PowerOnInit(void)
{
	FrameCun = 0;

	GIF_Init();

	for (int i = 0; i < GifInfo.NumImages; i++)
		GIF_Frame();

	if (FrameCun >= GifInfo.NumImages)
	{
		AudioInit((HardwareParamter_t *)&HardwareParamter, NULL);
	}

	return;
}

void PowerOnDeInit(void)
{
}

uint32_t PowerOnProcess(void * Message, uint8_t flag)
{
	t_msg *msg = (t_msg *)Message;

	if(msg->u64.type == TOUCH_TYPE)
	{
		GUI_PID_STATE State;
		State.x = ((int)(msg->u64.time&0x0000ffff));
		State.y = 480-(int)(msg->u64.time>>16);
		State.Pressed = msg->u64.val;
		State.Layer = msg->u64.spec;

		GUI_TOUCH_StoreStateEx(&State);

		GUI_Exec();	
	}

	return 0;
}
