
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

typedef LONG(__thiscall* ViewportWndProcFunc)(LPVOID thisParam, UINT message, WPARAM wParam, LPARAM lParam);
typedef void(__thiscall* ProcessDeferredMessagesFunc)(LPVOID thisParam);
typedef DWORD(__thiscall* UpdateInputsFunc)(LPVOID thisParam);
typedef void(__thiscall* UpdateBattleBindsMenuFunc)(LPVOID thisParam, DWORD menuType);
typedef DWORD(__thiscall* SetBattleBindFunc)(LPVOID thisParam);
typedef DWORD(__thiscall* SetBattleBindFunc)(LPVOID thisParam);
typedef DWORD(__thiscall* GetKeyStateFunc)(LPVOID thisParam, DWORD key);
typedef DWORD(__fastcall* InitNotification1Func)(LPVOID notification);
typedef void(__fastcall* InitNotification2Func)(LPVOID notification);
typedef void(__cdecl* DisplayNotificationFunc)(LPVOID notification, DWORD flag1, DWORD useBackground);

struct Notification
{
    DWORD padding1[2];
    float x; // 0x8
    float y; // 0xc
    float pos3; // 0x10
    float pos4; // 0x14
    float float1; // 0x18
    DWORD padding2[3];
    DWORD fName; // 0x28
    DWORD padding3[3];
    float float3; // 0x38
    float float4; // 0x3c
    DWORD padding4[69];
};
static_assert(sizeof(Notification) == 0x154);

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
InitNotification1Func GetInitNotification1();
InitNotification2Func GetInitNotification2();
DisplayNotificationFunc GetDisplayNotification();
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
DWORD GetControllerBindsMenu1();
DWORD GetControllerBindsMenu2();
DWORD GetControllerBindsMenuPlayer(DWORD menu);
DWORD GetFNameTable();
char16_t** GetMomMasterKeyFNameTableEntry(DWORD table);
DWORD GetMomMasterKeyFNameId();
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
