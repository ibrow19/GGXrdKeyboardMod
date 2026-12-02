#include <xrd-module.h>
#include <Psapi.h>
#include <cassert>

static DWORD GModuleBase = 0;

void InitXrdModuleBase()
{
    const char* exeName = "GuiltyGearXrd.exe";
    HMODULE module = GetModuleHandleA(exeName);
    if (!module)
    {
        return;
    }

    HANDLE process = GetCurrentProcess();
    if (!process)
    {
        return;
    }

    MODULEINFO info;
    if (!GetModuleInformation(process, module, &info, sizeof(MODULEINFO)))
    {
        return;
    }
    GModuleBase = (DWORD)(info.lpBaseOfDll);
}

ViewportWndProcFunc GetViewportWndProc()
{
    return (ViewportWndProcFunc)(GModuleBase + 0x94bfb0);
}

ProcessDeferredMessagesFunc GetProcessDeferredMessages()
{
    return (ProcessDeferredMessagesFunc)(GModuleBase + 0x94ed80);
}

UpdateInputsFunc GetUpdateInputs()
{
    return (UpdateInputsFunc)(GModuleBase + 0xb96010);
}

UpdateBattleBindsMenuFunc GetUpdateBattleBindsMenu()
{
    return (UpdateBattleBindsMenuFunc)(GModuleBase + 0xbe24d0);
}

SetBattleBindFunc GetSetBattleBind()
{
    return (SetBattleBindFunc)(GModuleBase + 0xbe0820);
}

GetKeyStateFunc GetGetKeyStateFunc()
{
    return (GetKeyStateFunc)(GModuleBase + 0xb94f70);
}

InitNotification1Func GetInitNotification1()
{
    return (InitNotification1Func)(GModuleBase + 0x979cf0);
}

InitNotification2Func GetInitNotification2()
{
    return (InitNotification2Func)(GModuleBase + 0x9a1880);
}

DisplayNotificationFunc GetDisplayNotification()
{
    return (DisplayNotificationFunc)(GModuleBase + 0x9b0570);
}

DWORD GetControllerReservationPaddingLocation()
{
    return GModuleBase + 0xc1e794;
}

DWORD GetControllerReservationJumpLocation()
{
    return GModuleBase + 0xc1e801;
}

DWORD GetKeyboardMenuInputInstruction()
{
    return GModuleBase + 0xb96188;
}

DWORD GetKeyboardBattleInputInstruction()
{
    return GModuleBase + 0xb961cf;
}

DWORD GetP1MenuMaskClearInstruction()
{
    return GModuleBase + 0xb96018;
}

DWORD GetP2MenuMaskClearInstruction()
{
    return GModuleBase + 0xb9602a;
}

DWORD GetP1BattleMaskClearInstruction()
{
    return GModuleBase + 0xb96021;
}

DWORD GetP2BattleMaskClearInstruction()
{
    return GModuleBase + 0xb9603c;
}

DWORD GetDisplayBattleKeyBindsInstruction()
{
    return GModuleBase + 0xbe2d23;
}

DWORD GetKeyBindOtherSideErrorInstruction()
{
    return GModuleBase + 0xbe09a5;
}

DWORD GetControllerBindsMenu1()
{
    return GModuleBase + 0x1bfba80;
}

DWORD GetControllerBindsMenu2()
{
    return GModuleBase + 0x1bfb8e0;
}

DWORD GetControllerBindsMenuPlayer(DWORD menu)
{
    return *(DWORD*)(menu + 0x8);
}

DWORD& GetJoystick2ValidFlag()
{
    DWORD joysticks = *(DWORD*)(GModuleBase + 0x17359b4);
    assert(joysticks);

    // Valid flag in second joystick
    return *(DWORD*)(joysticks + 0x1fc + 0x1f0);
}

char* GetMenuKeyBinds()
{
    return (char*)(GModuleBase + 0x1adb6d0);
}

DWORD* GetBattleKeyBinds(DWORD player)
{
    return (DWORD*)(GModuleBase + 0x1afdbc4 + player * BattleBindsSize);
}

InputMaskPair* GetMenuInputMaskPairs()
{
    return (InputMaskPair*)(GModuleBase + 0x15dd1d8);
}

DWORD GetInputActor()
{
    DWORD ptr1 = *(DWORD*)(GModuleBase + 0x1c9cfa0);
    assert(ptr1);
    DWORD ptr2 = *(DWORD*)(ptr1 + 0x28);
    assert(ptr2);
    return ptr2;
}

static constexpr DWORD InputMaskDataSize = 0x38;
DWORD& GetMenuMask(DWORD inputActor, DWORD player)
{
    return *(DWORD*)(inputActor + 0x50 + player * InputMaskDataSize);
}

DWORD& GetBattleMask(DWORD inputActor, DWORD player)
{
    return *(DWORD*)(inputActor + 0x6c + player * InputMaskDataSize);
}

DWORD& GetP2MenuMask(DWORD inputActor)
{
    return *(DWORD*)(inputActor + 0x88);
}

DWORD GetFNameTable()
{
    DWORD menuObject = *(DWORD*)(GModuleBase + 0x1611d2c);
    assert(menuObject);
    DWORD ptr1 = *(DWORD*)(menuObject + 0x4);
    assert(ptr1);
    DWORD ptr2 = *(DWORD*)(ptr1 + 0x514);
    assert(ptr2);
    DWORD tablePtr = *(DWORD*)(ptr2 + 0xc);
    assert(tablePtr);
    return tablePtr;
}

char16_t** GetMomMasterKeyFNameTableEntry(DWORD table)
{
    return (char16_t**)(table + 0x45c18);
}

DWORD GetMomMasterKeyFNameId()
{
    return GModuleBase + 0x12e28a4;
}
