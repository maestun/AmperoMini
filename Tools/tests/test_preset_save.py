"""Run the MCU SAVE callback on the host with emWin and flash replaced by spies."""

import re
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

SCREEN = Path(__file__).resolve().parents[2] / "MainMCU/GUI/Screens/preset_save_screen.c"

STUBS = r"""
#include <assert.h>
#include <stdint.h>
#include <string.h>
#define GUI_ID_USER 0x800
#define GUI_ID_MULTIEDIT0 0x190
#define GUI_COUNTOF(a) (sizeof(a)/sizeof((a)[0]))
#define GUI_CONST_STORAGE const
typedef int WM_HWIN;
typedef int GUI_BITMAP;
typedef struct {int MsgId,hWin,hWinSrc; struct {int v;} Data;} WM_MESSAGE;
enum {WM_INIT_DIALOG, WM_NOTIFY_PARENT, WM_PAINT, WM_NOTIFICATION_CLICKED,
      WM_NOTIFICATION_RELEASED, SAVE_WORK_STATE, NORMAL_WORKING_STATE};
enum {USER_BANK_NUM_MIN=0, SYS_BANK_NUM_MIN=99, TOTAL_BANK_NUM=198};
enum {BUTTON_BI_UNPRESSED=1, BUTTON_BI_PRESSED=2};
static int theme, source, writes, renamed, keys[30];
static char field[17];
static uint8_t active[] = "0123456789ABCDEF";
#define GetSkin(p) (*(p)=theme)
#define GetBankNum() source
#define GetPageUpState() 42
#define WM_GetId(h) (h)
#define WM_GetDialogItem(h,id) ((id)==GUI_ID_MULTIEDIT0 ? 0 : (id))
#define MULTIEDIT_SetText(h,s) (assert((h)==ID_MULTIEDIT_0), strcpy(field,s))
#define MULTIEDIT_GetTextSize(h) strlen(field)
#define MULTIEDIT_GetText(h,s,n) (assert((h)==ID_MULTIEDIT_0),assert((n)==17),memcpy(s,field,n))
#define BUTTON_SetBitmap(h,mode,img) (assert(img),keys[(h)-ID_BUTTON_6]|=(mode))
#define BUTTON_SetSkin(h,draw) do {if ((h)>=ID_BUTTON_6 && (h)<=ID_BUTTON_35) keys[(h)-ID_BUTTON_6]=4;} while(0)
static uint8_t *GetBankName(unsigned n) { assert(n==source); return active; }
static void SetBankName(uint8_t *s) { assert(!strcmp((char*)s,"Edited")); renamed++; }
static void SavePara(unsigned n) { assert(renamed==1 && n==source%99); writes++; }
"""

CHECK = r"""
int main(void) {
    for (theme=0; theme<=8; ++theme) {
        for (source=0; source<198; ++source) {
            WM_MESSAGE m={.MsgId=WM_INIT_DIALOG,.hWin=1};
            writes=renamed=0;
            memset(keys,0,sizeof keys);
            _cbDialog(&m);
            for (int i=0;i<30;i++) assert(keys[i]==(theme<7?3:4));
            assert(!strcmp(field,"0123456789ABCDEF"));
            strcpy(field,"Edited");
            m.MsgId=WM_NOTIFY_PARENT;
            m.Data.v=WM_NOTIFICATION_RELEASED;
            m.hWinSrc=ID_BUTTON_0;
            _cbDialog(&m);
            assert(!writes && !renamed && !strcmp((char*)active,"0123456789ABCDEF"));
            m.MsgId=WM_INIT_DIALOG;
            _cbDialog(&m);
            strcpy(field,"Edited");
            m.MsgId=WM_NOTIFY_PARENT;
            m.hWinSrc=ID_BUTTON_1;
            _cbDialog(&m);
            assert(writes==1 && renamed==1);
        }
    }
}
"""


class TestPresetSave(unittest.TestCase):
    def test_save_dialog(self):
        cc = shutil.which("cc") or shutil.which("clang")
        if not cc:
            self.skipTest("C compiler unavailable")
        src = SCREEN.read_text()
        # Compile the actual callback, excluding emWin's layout and drawing code.
        declarations = src[src.index("#define ID_WINDOW_0"):src.index("static const GUI_WIDGET")]
        declarations = declarations.replace("extern GUI_CONST_STORAGE", "static GUI_CONST_STORAGE")
        state = src[src.index("WM_HWIN hWin_Save;"):src.index("static int _DrawSkin_BUTTON")]
        callback = src[src.index("static void _cbDialog"):src.index("void SaveWork1ms")]
        ignored = """WINDOW_SetBkColor BUTTON_SetFont BUTTON_SetText BUTTON_SetTextColor
            TEXT_SetTextColor TEXT_SetText TEXT_SetTextAlign TEXT_SetFont TEXT_SetBkColor
            MULTIEDIT_SetFont MULTIEDIT_EnableBlink MULTIEDIT_SetBkColor MULTIEDIT_SetTextColor
            MULTIEDIT_SetMaxNumChars MULTIEDIT_SetInsertMode MULTIEDIT_SetCursorOffset
            MULTIEDIT_AddText MULTIEDIT_AddKey WM_SetFocus GUI_DrawBitmap GUI_SetColor
            GUI_DrawRect WM_DefaultProc"""
        mocks = "".join(f"#define {fn}(...) ((void)0)\n" for fn in ignored.split())
        with tempfile.TemporaryDirectory() as tmp:
            harness = Path(tmp) / "dialog.c"
            harness.write_text(STUBS + mocks + declarations + state + callback + CHECK)
            binary = Path(tmp) / "dialog"
            subprocess.run([cc, "-std=c99", str(harness), "-o", str(binary)], check=True)
            subprocess.run([str(binary)], check=True)
