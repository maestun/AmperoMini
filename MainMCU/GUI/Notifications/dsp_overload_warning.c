/*
 * 跟踪 DSP 过载状态并控制警告窗口的显示。
 * Tracks DSP overload status and controls the warning dialog.
 */

#include "dsp_overload_warning.h"
#include "ui_text_and_theme.h"

extern GUI_CONST_STORAGE GUI_FONT GUI_FontExo2Medium26;

#define DSP_LOAD_COLOR_OK    0x0050D050U
#define DSP_LOAD_COLOR_WARN  0x0020C0FFU
#define DSP_LOAD_COLOR_CRIT  0x003030FFU
#define DSP_LOAD_COLOR_TRACK 0x00212426U
#define DSP_LOAD_REFRESH_MS  250

WM_HWIN Warning_h;
WM_HWIN ActiveWindow_hObj;

static uint8_t g_dsp_load_pct = 0;
static uint8_t g_dsp_overloaded = 0;
static WM_HWIN s_active_dsp_widget = 0;
static uint8_t s_painted_dsp_pct = 0xFFU;
static uint8_t s_painted_dsp_overloaded = 0xFFU;

#define ID_WINDOW_0 (GUI_ID_USER + 0x00)
#define ID_TEXT_0 (GUI_ID_USER + 0x01)
#define ID_TEXT_1 (GUI_ID_USER + 0x02)
#define ID_BUTTON_0 (GUI_ID_USER + 0x04)

static const GUI_WIDGET_CREATE_INFO _aDialogCreate[] = {
	{ WINDOW_CreateIndirect, "Window", ID_WINDOW_0, 90, 100, 620, 280, 0, 0x0, 0 },
	{ TEXT_CreateIndirect, "Text", ID_TEXT_0, 0, 0, 620, 80, 0, 0, 0 },
	{ TEXT_CreateIndirect, "Text", ID_TEXT_1, 0, 90, 620, 110, 0, 0, 0 },
	{ BUTTON_CreateIndirect, "", ID_BUTTON_0, 240, 200, 140, 60, 0, 0x0, 0 },
};

static uint32_t WarningFlag=0;

static void _cbDialog(WM_MESSAGE * pMsg) {
	WM_HWIN hItem;
	int     NCode;
	int     Id;
	char str[140];
	switch (pMsg->MsgId) {
	case WM_INIT_DIALOG:

		hItem = pMsg->hWin;
		WINDOW_SetBkColor(hItem, SetUserColor(COLOR_TEXT_BK2));
		hItem = WM_GetDialogItem(pMsg->hWin, ID_TEXT_0);
		TEXT_SetTextColor(hItem,SetUserColor(COLOR_TEXT_LIGHT_SPECIAL));
		TEXT_SetTextAlign(hItem, GUI_TA_HCENTER | GUI_TA_VCENTER);
		TEXT_SetFont(hItem, &GUI_Fontmp100ENCNRegular60);	
		TEXT_SetText(hItem, LoadString(STATIC_STR_CAUTION));
		hItem = WM_GetDialogItem(pMsg->hWin, ID_TEXT_1);
		TEXT_SetTextAlign(hItem, GUI_TA_HCENTER | GUI_TA_VCENTER);
		strcpy(str, LoadString(STATIC_STR_SYSOVERLOAD));
		strcat(str, "\n");			
		strcat(str, LoadString(STATIC_STR_REORGANIZE_EFFECTCHAIN1));
		strcat(str, LoadString(STATIC_STR_REORGANIZE_EFFECTCHAIN2));			
		TEXT_SetText(hItem, str);
		TEXT_SetTextColor(hItem, SetUserColor(COLOR_TEXT_LIGHT));
		TEXT_SetFont(hItem, &GUI_Fontmp100ENCNRegular34);

		hItem = WM_GetDialogItem(pMsg->hWin, ID_BUTTON_0);
		BUTTON_SetTextColor(hItem, BUTTON_CI_UNPRESSED,SetUserColor(COLOR_TEXT_LIGHT));
		BUTTON_SetFont(hItem, &GUI_Fontmp100ENCNRegular34);
		BUTTON_SetText(hItem, LoadString(STATIC_STR_OK));

		break;
	case WM_PAINT:
		GUI_SetColor(SetUserColor(COLOR_TEXT_LIGHT_SPECIAL));	
		GUI_DrawRect(0, 0, 619, 80);
		break;
	case WM_NOTIFY_PARENT:
		Id = WM_GetId(pMsg->hWinSrc);
		NCode = pMsg->Data.v;
		switch (Id) {
		case ID_BUTTON_0:
			switch (NCode) {
			case WM_NOTIFICATION_CLICKED:
				break;
			case WM_NOTIFICATION_RELEASED:
				GUI_EndDialog(Warning_h, 0);

				WM_EnableWindow(ActiveWindow_hObj);
				Warning_h = 0xffff;
				WarningFlag = 1;
				break;
			}
			break;
		}
		break;
	default:
		WM_DefaultProc(pMsg);
		break;
	}
}

void SetWarningFlag(void)
{
	WarningFlag=0;
}

void ResourcesWarning1ms(void)
{
	static uint32_t OldTime=0;
	static uint32_t cnt = 0;
	uint32_t NewTime = GetSysTime();

	if((NewTime - OldTime)>200)
	{
		OldTime = NewTime;

		uint32_t ProcessTime;
		GetAudioProcessTime(&ProcessTime);
		HardwareParamter.ProcessTime = ProcessTime;
		g_dsp_overloaded = (ProcessTime > DSP_OVERLOAD_THRESHOLD_US) ? 1U : 0U;
		g_dsp_load_pct = DspLoadCalcPercent(ProcessTime);

		if (s_active_dsp_widget && WM_IsWindow(s_active_dsp_widget) &&
		    ((g_dsp_load_pct != s_painted_dsp_pct) ||
		     (g_dsp_overloaded != s_painted_dsp_overloaded)))
		{
			WM_InvalidateWindow(s_active_dsp_widget);
		}

		if (ProcessTime > DSP_OVERLOAD_THRESHOLD_US)
		{
			cnt++;
			if (WM_IsWindow(Warning_h) == 0 && WarningFlag == 0 && cnt > 7)
			{
				cnt = 10;
				WarningFlag = 1;
				ResourcesWarningProcess();
			}
		}
		else
		{
		    cnt = 0;
            if(WM_IsWindow(Warning_h) != 0)
			{
				GUI_EndDialog(Warning_h, 0);
				WM_EnableWindow(ActiveWindow_hObj);
				Warning_h = 0xffff;
				WarningFlag = 1;
			}
		}
	}
}

uint8_t GetResourcesWarning(WM_HWIN *Warning)
{
	if (WM_IsWindow(Warning_h) == 0)
	{
		return 0;
	}
	else
	{
		*Warning = Warning_h;

		return 1;
	}
}

void ResourcesWarningProcess(void)
{
	Warning_h = GUI_CreateDialogBox(_aDialogCreate, GUI_COUNTOF(_aDialogCreate), _cbDialog, WM_HBKWIN, 0, 0);
	WM_SetStayOnTop(Warning_h, 1);
	GUI_Exec();
}

uint8_t GetDspLoadPercent(void)
{
	return g_dsp_load_pct;
}

uint8_t IsDspOverloaded(void)
{
	return g_dsp_overloaded;
}

static void _cbDspLoadWidget(WM_MESSAGE *pMsg)
{
	switch (pMsg->MsgId)
	{
	case WM_TIMER:
		WM_RestartTimer(pMsg->Data.v, DSP_LOAD_REFRESH_MS);
		if ((g_dsp_load_pct != s_painted_dsp_pct) ||
		    (g_dsp_overloaded != s_painted_dsp_overloaded))
		{
			WM_InvalidateWindow(pMsg->hWin);
		}
		break;
	case WM_DELETE:
		if (pMsg->hWin == s_active_dsp_widget)
		{
			s_active_dsp_widget = 0;
			s_painted_dsp_pct = 0xFFU;
			s_painted_dsp_overloaded = 0xFFU;
		}
		WM_DefaultProc(pMsg);
		break;
	case WM_PAINT:
	{
		GUI_RECT client_rect;
		GUI_RECT text_rect;
		char label[12];
		uint8_t pct = g_dsp_load_pct;
		uint8_t overloaded = g_dsp_overloaded;
		DspLoadLevel_t level = DspLoadGetLevel(pct, overloaded);
		GUI_COLOR bar_color;
		GUI_COLOR text_color;
		int bar_x0;
		int bar_y0;
		int bar_x1;
		int bar_y1;
		int bar_w;
		int fill_w;

		s_painted_dsp_pct = pct;
		s_painted_dsp_overloaded = overloaded;
		WM_GetClientRectEx(pMsg->hWin, &client_rect);

		switch (level)
		{
		case DSP_LOAD_LEVEL_CRIT:
			bar_color = DSP_LOAD_COLOR_CRIT;
			text_color = DSP_LOAD_COLOR_CRIT;
			break;
		case DSP_LOAD_LEVEL_WARN:
			bar_color = DSP_LOAD_COLOR_WARN;
			text_color = DSP_LOAD_COLOR_WARN;
			break;
		default:
			bar_color = DSP_LOAD_COLOR_OK;
			text_color = SetUserColor(COLOR_TEXT_LIGHT);
			break;
		}

		GUI_SetColor(SetUserColor(COLOR_BK));
		GUI_FillRect(client_rect.x0, client_rect.y0, client_rect.x1, client_rect.y1);

		DspLoadFormatText(label, pct, overloaded);
		text_rect.x0 = client_rect.x0;
		text_rect.y0 = client_rect.y0 + 2;
		text_rect.x1 = client_rect.x1;
		text_rect.y1 = client_rect.y1 - 18;
		GUI_SetTextMode(GUI_TM_TRANS);
		GUI_SetFont(&GUI_FontExo2Medium26);
		GUI_SetColor(text_color);
		GUI_DispStringInRect(label, &text_rect, GUI_TA_HCENTER | GUI_TA_VCENTER);

		bar_x0 = client_rect.x0 + 6;
		bar_x1 = client_rect.x1 - 6;
		bar_y0 = client_rect.y1 - 14;
		bar_y1 = client_rect.y1 - 4;
		bar_w = bar_x1 - bar_x0 + 1;

		GUI_SetColor(DSP_LOAD_COLOR_TRACK);
		GUI_AA_FillRoundedRect(bar_x0, bar_y0, bar_x1, bar_y1, 3);

		fill_w = (bar_w * (int)pct) / 100;
		if ((pct > 0U) && (fill_w < 4))
		{
			fill_w = 4;
		}
		if (fill_w > bar_w)
		{
			fill_w = bar_w;
		}
		if (fill_w > 0)
		{
			int fill_x1 = bar_x0 + fill_w - 1;
			GUI_SetColor(bar_color);
			if (fill_w >= 6)
			{
				GUI_AA_FillRoundedRect(bar_x0, bar_y0, fill_x1, bar_y1, 3);
			}
			else
			{
				GUI_FillRect(bar_x0, bar_y0, fill_x1, bar_y1);
			}
		}
		break;
	}
	default:
		WM_DefaultProc(pMsg);
		break;
	}
}

void DspLoadWidgetInit(WM_HWIN hWin)
{
	if (!WM_IsWindow(hWin))
	{
		return;
	}
	WM_ClrHasTrans(hWin);
	WM_SetCallback(hWin, _cbDspLoadWidget);
	s_active_dsp_widget = hWin;
	s_painted_dsp_pct = 0xFFU;
	s_painted_dsp_overloaded = 0xFFU;
	WM_CreateTimer(hWin, 0, DSP_LOAD_REFRESH_MS, 0);
	WM_InvalidateWindow(hWin);
}

void DspLoadWidgetUpdate(WM_HWIN hWin)
{
	if (!WM_IsWindow(hWin))
	{
		return;
	}
	if ((hWin != s_active_dsp_widget) ||
	    (g_dsp_load_pct != s_painted_dsp_pct) ||
	    (g_dsp_overloaded != s_painted_dsp_overloaded))
	{
		s_active_dsp_widget = hWin;
		WM_InvalidateWindow(hWin);
	}
}
