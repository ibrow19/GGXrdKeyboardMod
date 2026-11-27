
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

typedef LONG(__thiscall* ViewportWndProcFunc)(LPVOID thisParam, UINT message, WPARAM wParam, LPARAM lParam);
typedef void(__thiscall* ProcessDeferredMessagesFunc)(LPVOID thisParam);
typedef DWORD(__fastcall* UpdateInputsFunc)(DWORD param);

void InitXrdModuleBase();
ViewportWndProcFunc GetViewportWndProc();
ProcessDeferredMessagesFunc GetProcessDeferredMessages();
UpdateInputsFunc GetUpdateInputs();
DWORD GetControllerReservationPaddingLocation();
DWORD GetControllerReservationJumpLocation();
DWORD GetKeyboardMenuInputInstruction();
DWORD GetInputActor();
DWORD& GetP1MenuMask(DWORD inputActor);
DWORD& GetP2MenuMask(DWORD inputActor);
