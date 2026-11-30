
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

typedef LONG(__thiscall* ViewportWndProcFunc)(LPVOID thisParam, UINT message, WPARAM wParam, LPARAM lParam);
typedef void(__thiscall* ProcessDeferredMessagesFunc)(LPVOID thisParam);
typedef DWORD(__thiscall* UpdateInputsFunc)(LPVOID thisParam);
typedef void(__thiscall* UpdateBattleBindsMenuFunc)(LPVOID thisParam, DWORD menuType);
typedef DWORD(__thiscall* SetBattleBindFunc)(LPVOID thisParam);
typedef DWORD(__thiscall* SetBattleBindFunc)(LPVOID thisParam);
typedef DWORD(__thiscall* GetKeyStateFunc)(LPVOID thisParam, DWORD key);

struct InputMaskPair
{
    DWORD index;
    DWORD mask;
};

void InitXrdModuleBase();
ViewportWndProcFunc GetViewportWndProc();
ProcessDeferredMessagesFunc GetProcessDeferredMessages();
UpdateInputsFunc GetUpdateInputs();
UpdateBattleBindsMenuFunc GetUpdateBattleBindsMenu();
SetBattleBindFunc GetSetBattleBind();
GetKeyStateFunc GetGetKeyStateFunc();
DWORD GetControllerReservationPaddingLocation();
DWORD GetControllerReservationJumpLocation();
DWORD GetKeyboardMenuInputInstruction();
DWORD GetKeyboardBattleInputInstruction();
DWORD GetP1MenuMaskClearInstruction();
DWORD GetP2MenuMaskClearInstruction();
DWORD GetP1BattleMaskClearInstruction();
DWORD GetP2BattleMaskClearInstruction();
DWORD GetDisplayBattleKeyBindsInstruction();
DWORD GetKeyBindOtherSideErrorInstruction();
DWORD GetP2ControllerBindsMenu();
DWORD& GetJoystick2ValidFlag();
// For some reason menu key binds are a char array but battle key binds are not
char* GetMenuKeyBinds();
DWORD* GetBattleKeyBinds(DWORD player);
InputMaskPair* GetMenuInputMaskPairs();
DWORD GetInputActor();
DWORD& GetMenuMask(DWORD inputActor, DWORD player);
DWORD& GetBattleMask(DWORD inputActor, DWORD player);

static constexpr DWORD BattleBindsSize = 0x50;
static constexpr DWORD BattleBindCount = 19;
constexpr DWORD MenuBindCount = 14;
