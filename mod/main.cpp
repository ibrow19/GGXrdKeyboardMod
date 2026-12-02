#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winuser.h>
#include <hidusage.h>
#include <detours.h>
#include <xrd-module.h>

static constexpr char AppName[] = "XrdKeyboardMod";

struct RegisteredKeyboard
{
    HANDLE handle;
    static constexpr DWORD KeyCount = 256;

    // Whether each key is currently pressed down. Keys indexed by windows virtual key code, 
    // same as how UE3 stores states (See WinViewport.cpp)
    // UINT rather than bool for consistency with UE3
    UINT keyStates[KeyCount];

    // Whether key was pressed this frame. Required for some menu input handling.
    // double buffered so it can be cleared in ProcessDeferrededMessages.
    UINT keyPresses[2][KeyCount];
    DWORD activePressBuffer = 0;

    static constexpr USHORT RegisterKey = 0x0d;
    static constexpr USHORT UnregisterKey = 0x1b;
    static constexpr USHORT SwapPlayerKey = 0x0d;
    static constexpr UINT HeldFramesForUnregister = 180;
    // Tracker for how many frames Enter has been held to trigger unregister
    UINT unregisterFrames = 0;
};
struct InputNotificationState
{
    char16_t* originalFNameTableEntry;
    char16_t** fNameTableEntry;
    bool active;
    DWORD counter;
    static constexpr DWORD FrameDuration = 180;
};
struct InputState
{
    static constexpr DWORD MaxKeyboards = 2;
    RegisteredKeyboard keyboards[MaxKeyboards];
    InputNotificationState notification;

    // While the game does have unused memory allocated for p2 key binds,
    // using those could leave the player with odd bugs when they stop
    // using the mod. So to be safe we'll just use separate binds.
    DWORD p2BattleKeyBinds[BattleBindsSize / sizeof(DWORD)];

    // Since windows doesn't clearly define a maximum RAWINPUT device count 
    // we may need to reallocate the buffer for GetRawInputDeviceList. To 
    // avoid constant malloc calls we'll keep the buffer around between 
    // frames and only increase it when necessary. The default of 256 should 
    // cover 99% of cases though.
    static constexpr DWORD DefaultDeviceCount = 256;
    DWORD deviceCount = 0;
    RAWINPUTDEVICELIST* deviceList = nullptr;
};
static InputState GInputState = {};

struct Detourer
{
    LONG DetourViewportWndProc(UINT message, WPARAM wParam, LPARAM lParam);
    void DetourProcessDeferredMessages();
    DWORD DetourUpdateInputs();
    void DetourUpdateBattleBindsMenu(DWORD menuType);
    DWORD DetourSetBattleBind();
    DWORD DetourGetKeyState(DWORD key);
    static ViewportWndProcFunc realViewportWndProc;
    static ProcessDeferredMessagesFunc realProcessDeferredMessages;
    static UpdateInputsFunc realUpdateInputs; 
    static UpdateBattleBindsMenuFunc realUpdateBattleBindsMenu; 
    static SetBattleBindFunc realSetBattleBind; 
    static GetKeyStateFunc realGetKeyState; 

    // When detouring getting key states, which player to get key states from.
    static DWORD activeKeyboard;
};
ViewportWndProcFunc Detourer::realViewportWndProc = nullptr;
ProcessDeferredMessagesFunc Detourer::realProcessDeferredMessages = nullptr;
UpdateInputsFunc Detourer::realUpdateInputs = nullptr;
UpdateBattleBindsMenuFunc Detourer::realUpdateBattleBindsMenu = nullptr;
SetBattleBindFunc Detourer::realSetBattleBind = nullptr;
GetKeyStateFunc Detourer::realGetKeyState = nullptr;
DWORD Detourer::activeKeyboard = 0;

static void LastErrorMessageBox()
{
    LPVOID message;
    DWORD error = GetLastError();
    FormatMessage(
            FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
            NULL,
            error,
            MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
            (LPTSTR)&message,
            0, NULL);
    MessageBox(NULL, (LPCTSTR)message, AppName, MB_OK);
    LocalFree(message);
}

static void InitRawInput()
{
    RAWINPUTDEVICE keyIn;
    keyIn.usUsagePage = HID_USAGE_PAGE_GENERIC;
    keyIn.usUsage = HID_USAGE_GENERIC_KEYBOARD;
    keyIn.dwFlags = 0;
    keyIn.hwndTarget = 0;
    if (!RegisterRawInputDevices(&keyIn, 1, sizeof(RAWINPUTDEVICE)))
    {
        LastErrorMessageBox();
    }
}

static void InitNotification()
{
    InputNotificationState& notif = GInputState.notification;
    DWORD fNameTable = GetFNameTable();
    notif.fNameTableEntry = GetMomMasterKeyFNameTableEntry(fNameTable);
    notif.originalFNameTableEntry = *notif.fNameTableEntry;
}

static void SetNotification(char16_t* message)
{
    InputNotificationState& notif = GInputState.notification;
    notif.active = true;
    notif.counter = 0;
    *notif.fNameTableEntry = message;
}

static void TickNotification()
{
    InputNotificationState& notif = GInputState.notification;
    if (notif.active)
    {
        if (notif.counter < InputNotificationState::FrameDuration)
        {
            ++notif.counter;
            InitNotification1Func init1 = GetInitNotification1();
            InitNotification2Func init2 = GetInitNotification2();
            DisplayNotificationFunc display = GetDisplayNotification();

            Notification notifDisplay;
            init1(&notifDisplay);
            init2(&notifDisplay);
            notifDisplay.y = 50.f;

            // We need to hijack an fname for this so we're using something
            // from MOM mode which shouldn't be disruptive to use. If for some 
            // reason someone plays MOM mode with this mod they may get some 
            // broken UI elements.
            notifDisplay.fName = GetMomMasterKeyFNameId();

            display(&notifDisplay, 0 , 1);
        }
        else
        {
            notif.active = false;
            notif.counter = 0;
            *notif.fNameTableEntry = notif.originalFNameTableEntry;
        }
    }
}

static void ProcessRawInput(const RAWINPUT& rawIn)
{
    const RAWKEYBOARD& rawKey = rawIn.data.keyboard;

    // Ignore extended keys
    if ((rawKey.Flags & RI_KEY_E0) || (rawKey.Flags & RI_KEY_E1))
    {
        return;
    }

    UINT keyPress = !(rawKey.Flags & RI_KEY_BREAK);
    // Attempt to find matching registered keyboard handle to process input 
    bool processed = false;
    for (DWORD i = 0; i < InputState::MaxKeyboards; ++i)
    {
        RegisteredKeyboard& keyboard = GInputState.keyboards[i];
        if (keyboard.handle == rawIn.header.hDevice)
        {
            keyboard.keyStates[rawKey.VKey] = keyPress;
            processed = true;
            // Put into non-active buffer, will be set to active buffer in ProcessDefferedMessages
            keyboard.keyPresses[(keyboard.activePressBuffer + 1) % 2][rawKey.VKey] = keyPress;
            break;
        }
    }

    // Attempt to register if enter was pressed on a non-registered keyboard.
    if (!processed && keyPress && rawKey.VKey == RegisteredKeyboard::RegisterKey)
    {
        for (DWORD i = 0; i < InputState::MaxKeyboards; ++i)
        {
            RegisteredKeyboard& keyboard = GInputState.keyboards[i];
            if (!keyboard.handle)
            {
                keyboard.handle = rawIn.header.hDevice;
                if (i == 0)
                {
                    SetNotification(u"Keyboard 1 registered");
                }
                else
                {
                    SetNotification(u"Keyboard 2 registered");
                }
                break;
            }
        }
    }
}

LONG Detourer::DetourViewportWndProc(UINT message, WPARAM wParam, LPARAM lParam)
{
    if (message == WM_INPUT)
    {
        // For reasons not made clear to me by the documentation, if we don't
        // call GetRawInputData for RID_HEADER first, calling with RID_INPUT
        // will fail
        RAWINPUT rawInput;
        HRAWINPUT inputHandle = (HRAWINPUT)lParam;
        UINT inputSize = sizeof(RAWINPUTHEADER);
        UINT result = GetRawInputData(inputHandle, RID_HEADER, &rawInput, &inputSize, sizeof(RAWINPUTHEADER));
        if (result == -1)
        {
            MessageBox(NULL, "Failed to get raw input header", AppName, MB_OK);
            LastErrorMessageBox();
        }
        else
        {
            inputSize = sizeof(rawInput);
            result = GetRawInputData(inputHandle, RID_INPUT, &rawInput, &inputSize, sizeof(RAWINPUTHEADER));
            if (result == -1)
            {
                MessageBox(NULL, "Failed to get raw input body", AppName, MB_OK);
                LastErrorMessageBox();
            }
            else if (result > 0)
            {
                ProcessRawInput(rawInput);
            }
        }
    }
    return realViewportWndProc(this, message, wParam, lParam);
}

void Detourer::DetourProcessDeferredMessages()
{
    // Should we be handling notification displaying when processing keyboard
    // input? Almost certainly not. But until we find a better place for this
    // or a strong reason it shouldn't be here then it might as well be here.
    TickNotification();

    // We need to signal that the second controller (now used by the
    // second keyboard) is a valid controller for controller selection.
    // We do that by setting this flag in the relevant Joystick
    // Need to continuously set this each frame to account for the fact 
    // that mod could be injected while second controller connected then
    // later diconnected clearing this flag again.
    if (GInputState.keyboards[1].handle)
    {
        GetJoystick2ValidFlag() = 1;
    }

    // Grow device list if necessary
    UINT currentDeviceCount = 0;
    GetRawInputDeviceList(NULL, &currentDeviceCount, sizeof(RAWINPUTDEVICELIST));
    if (currentDeviceCount > GInputState.deviceCount)
    {
        delete [] GInputState.deviceList;
        GInputState.deviceCount = currentDeviceCount;
        GInputState.deviceList = new RAWINPUTDEVICELIST[currentDeviceCount];
    }
    // Ignore device list if getting devices fails
    if (GetRawInputDeviceList(GInputState.deviceList, &currentDeviceCount, sizeof(RAWINPUTDEVICELIST)) == -1)
    {
        currentDeviceCount = 0;
    }

    // Handle unregistering keyboards after unregister key held long enough
    for (DWORD i = 0; i < InputState::MaxKeyboards; ++i)
    {
        RegisteredKeyboard& keyboard = GInputState.keyboards[i];
        if (keyboard.handle)
        {
            // Swap press buffers and clear old presses.
            memset(keyboard.keyPresses[keyboard.activePressBuffer], 0, sizeof(keyboard.keyPresses[0]));
            keyboard.activePressBuffer = (keyboard.activePressBuffer + 1) % 2;

            bool found = false;
            for (DWORD j = 0; j < currentDeviceCount; ++j)
            {
                if (GInputState.deviceList[j].hDevice == keyboard.handle)
                {
                    found = true;
                    break;
                }
            }
            if (!found)
            {
                memset(&keyboard, 0, sizeof(keyboard));
                if (i == 0)
                {
                    SetNotification(u"Keyboard 1 disconnected");
                }
                else
                {
                    SetNotification(u"Keyboard 2 disconnected");
                }
            }
            else 
            {
                if (keyboard.keyStates[RegisteredKeyboard::UnregisterKey])
                {
                    ++keyboard.unregisterFrames;
                    if (keyboard.unregisterFrames >= RegisteredKeyboard::HeldFramesForUnregister)
                    {
                        memset(&keyboard, 0, sizeof(keyboard));
                        if (i == 0)
                        {
                            SetNotification(u"Keyboard 1 unregistered");
                        }
                        else
                        {
                            SetNotification(u"Keyboard 2 unregistered");
                        }
                    }
                }
                else
                {
                    keyboard.unregisterFrames = 0;
                }


                // Ctrl + swap key press swaps player if other keyboard is unused.
                constexpr UINT ctrlKey = 0x11;
                RegisteredKeyboard& otherKeyboard = GInputState.keyboards[(i + 1) % 2];
                if (!otherKeyboard.handle
                && keyboard.keyPresses[keyboard.activePressBuffer][RegisteredKeyboard::SwapPlayerKey] 
                && keyboard.keyStates[ctrlKey])
                {
                    memcpy(&otherKeyboard, &keyboard, sizeof(keyboard));
                    memset(&keyboard, 0, sizeof(keyboard));
                    if (i == 0)
                    {
                        SetNotification(u"Swapped keyboard 1 to player 2");
                    }
                    else
                    {
                        SetNotification(u"Swapped keyboard 2 to player 1");
                    }
                    break;
                }
            }
        }
    }

    realProcessDeferredMessages(this);
}

DWORD Detourer::DetourUpdateInputs()
{
    char* menuBinds = GetMenuKeyBinds();
    InputMaskPair* menuMaskPairs = GetMenuInputMaskPairs();
    for (DWORD i = 0; i < InputState::MaxKeyboards; ++i)
    {
        DWORD& menuMask = GetMenuMask((DWORD)this, i);
        DWORD& battleMask = GetBattleMask((DWORD)this, i);

        // Clear masks since native code no longer does it with our changes.
        menuMask = 0;
        battleMask = 0;

        const RegisteredKeyboard& keyboard = GInputState.keyboards[i];
        if (keyboard.handle)
        {
            for (DWORD j = 0; j < MenuBindCount; ++j)
            {
                UINT key = (UINT)menuBinds[j];
                if ((key < RegisteredKeyboard::KeyCount) && keyboard.keyStates[key])
                {
                    menuMask |= menuMaskPairs[j].mask;
                }
            }

            DWORD* battleBinds;
            if (i == 0)
            {
                battleBinds = GetBattleKeyBinds(0);
            }
            else
            {
                battleBinds = GInputState.p2BattleKeyBinds;
            }
            DWORD battleMaskValue = 1;
            for (DWORD j = 0; j < BattleBindCount; ++j)
            {
                UINT key = (UINT)battleBinds[j];
                if ((key < RegisteredKeyboard::KeyCount) && keyboard.keyStates[key])
                {
                    battleMask |= battleMaskValue;
                }
                battleMaskValue <<= 1;
            }
        }
    }
    return realUpdateInputs(this);
}

void Detourer::DetourUpdateBattleBindsMenu(DWORD menuType)
{
    if (((DWORD)this == GetControllerBindsMenu1()
     || (DWORD)this == GetControllerBindsMenu2())
    && GetControllerBindsMenuPlayer((DWORD)this))
    {
        DWORD* p1Binds = GetBattleKeyBinds(0);
        DWORD* p2Binds = GetBattleKeyBinds(1);
        DWORD* modP2Binds = GInputState.p2BattleKeyBinds;
        BYTE tempBinds[BattleBindsSize];

        // When handling p2 menu, copy p2 to p1 binds so they get displayed
        // (It always tries to display p1 binds)
        memcpy(tempBinds, p1Binds, BattleBindsSize);
        memcpy(p1Binds, modP2Binds, BattleBindsSize);
   
        // Copy mod p2 binds to game's p2 binds while update happens
        memcpy(p2Binds, modP2Binds, BattleBindsSize);

        realUpdateBattleBindsMenu(this, menuType);

        // Don't copy p1 binds back to p2 as they might have been updated
        // during the above call
        memcpy(p1Binds, tempBinds, BattleBindsSize);

        // Copy back p2 binds and clear game's p2 binds to avoid any issues.
        memcpy(modP2Binds, p2Binds, BattleBindsSize);
        memset(p2Binds, 0, BattleBindsSize);
    }
    else
    {
        realUpdateBattleBindsMenu(this, menuType);
    }
}

DWORD Detourer::DetourSetBattleBind()
{
    DWORD returnVal;

    // Adjust input for which player this menu is for.
    // We could simplify this condition without explicitly comparing to these
    // to menus but I'm not 100% sure some other menus don't use this function.
    DWORD menu1 = GetControllerBindsMenu1();
    DWORD menu2 = GetControllerBindsMenu2();
    if ((DWORD)this == GetControllerBindsMenu1()
     || (DWORD)this == GetControllerBindsMenu2())
    {
        activeKeyboard = !!GetControllerBindsMenuPlayer((DWORD)this);
    }
    else
    {
        activeKeyboard = 0;
    }

    // reset active keyboard so other functions we don't explicitly manage always get
    // input from keyboard 1
    returnVal = realSetBattleBind(this);
    activeKeyboard = 0;
    return returnVal;
}

DWORD Detourer::DetourGetKeyState(DWORD key)
{
    if (key < RegisteredKeyboard::KeyCount && activeKeyboard < InputState::MaxKeyboards)
    {
        RegisteredKeyboard& keyboard = GInputState.keyboards[activeKeyboard];
        if (keyboard.handle)
        {
            // Clear key states on a successful press for a key.
            // Prevents cases where menu back button is bound as a battle bind
            // exiting out of the menu after binding.
            DWORD press = keyboard.keyPresses[keyboard.activePressBuffer][key];
            if (press)
            {
                keyboard.keyStates[key] = 0;
            }
            return press;
        }
    }
    return 0;
}

static void MakeRegionWritable(DWORD base, DWORD size)
{
    constexpr DWORD regionSize = 0x10000;
    DWORD end = base + size;
    DWORD extra = (DWORD)base & (regionSize - 1);
    DWORD pageStart = base - extra;

    while (pageStart < end)
    {
        DWORD oldPerms;
        BOOL bSuccess = VirtualProtect((LPVOID)base, regionSize, PAGE_EXECUTE_READWRITE, &oldPerms);
        if (!bSuccess)
        {
            LastErrorMessageBox();
        }
        pageStart += regionSize;
    }
}

static void InitDetours()
{
    Detourer::realUpdateInputs = GetUpdateInputs();
    Detourer::realViewportWndProc = GetViewportWndProc();
    Detourer::realProcessDeferredMessages = GetProcessDeferredMessages();
    Detourer::realUpdateBattleBindsMenu = GetUpdateBattleBindsMenu();
    Detourer::realSetBattleBind = GetSetBattleBind();
    Detourer::realGetKeyState = GetGetKeyStateFunc();
    LONG (Detourer::* detourViewportWndProc)(UINT, WPARAM, LPARAM) = &Detourer::DetourViewportWndProc;
    void (Detourer::* detourProcessDeferredMessages)(void) = &Detourer::DetourProcessDeferredMessages;
    DWORD (Detourer::* detourUpdateInputs)(void) = &Detourer::DetourUpdateInputs;
    void (Detourer::* detourUpdateBattleBindsMenu)(DWORD) = &Detourer::DetourUpdateBattleBindsMenu;
    DWORD (Detourer::* detourSetBattleBind)(void) = &Detourer::DetourSetBattleBind;
    DWORD (Detourer::* detourGetKeyState)(DWORD) = &Detourer::DetourGetKeyState;

    DetourTransactionBegin();
    DetourAttach(&(PVOID&)Detourer::realUpdateInputs, *(PBYTE*)&detourUpdateInputs);
    DetourAttach(&(PVOID&)Detourer::realViewportWndProc, *(PBYTE*)&detourViewportWndProc);
    DetourAttach(&(PVOID&)Detourer::realProcessDeferredMessages, *(PBYTE*)&detourProcessDeferredMessages);
    DetourAttach(&(PVOID&)Detourer::realUpdateBattleBindsMenu, *(PBYTE*)&detourUpdateBattleBindsMenu);
    DetourAttach(&(PVOID&)Detourer::realSetBattleBind, *(PBYTE*)&detourSetBattleBind);
    DetourAttach(&(PVOID&)Detourer::realGetKeyState, *(PBYTE*)&detourGetKeyState);
    DetourTransactionCommit();
}

static void InitControllerReservation()
{
    // code at jump point is something like:
    // for (int i = 0; i < NumJoysticks; ++i)
    // {
    //      AddNewJoystickIfAvailable(i);
    // }
    // We change the start to "int i = 2" so that the first two controller 
    // slots are never used so nothing ever overlaps with keyboard inputs.
    // this is done by replacing a register clear with a jump to some padding
    // instructions between functions that we've replaced with instructions
    // setting the register to 1.
    DWORD functionPadding = GetControllerReservationPaddingLocation();
    DWORD jumpPoint = GetControllerReservationJumpLocation();

    MakeRegionWritable(functionPadding, 7);
    MakeRegionWritable(jumpPoint, 2);

    BYTE* paddingBytes = (BYTE*)(functionPadding);
    BYTE* jumpBytes = (BYTE*)(jumpPoint);

    // Jump to padding bytes
    jumpBytes[0] = 0xeb;
    jumpBytes[1] = 0x91;

    // mov ebx 2
    // then jump to just after the instruction that jumped here
    paddingBytes[0] = 0xbb;
    paddingBytes[1] = 0x02;
    paddingBytes[2] = 0x00;
    paddingBytes[3] = 0x00;
    paddingBytes[4] = 0x00;
    paddingBytes[5] = 0xeb;
    paddingBytes[6] = 0x68;
}

static void ReplaceWithNop(DWORD instruction, DWORD count)
{
    MakeRegionWritable(instruction, count);
    BYTE* bytes = (BYTE*)(instruction);
    for (DWORD i = 0; i < count; ++i)
    {
        bytes[i] = 0x90;
    }
}

static void InitInputManagementInstructions()
{
    // These instructions set the menu/battle input masks based on keyboard
    // input. Since we are using our own bindings we replace them with NOPs.
    ReplaceWithNop(GetKeyboardMenuInputInstruction(), 3);
    ReplaceWithNop(GetKeyboardBattleInputInstruction(), 3);

    // Instructions clearing input masks at start of input actor tick.
    // We want to do our own handling of these masks at the start of the
    // function. So we remove the native clearing and clear them ourself
    // before doing the modifications we want.
    ReplaceWithNop(GetP1MenuMaskClearInstruction(), 3);
    ReplaceWithNop(GetP2MenuMaskClearInstruction(), 6);
    ReplaceWithNop(GetP1BattleMaskClearInstruction(), 3);
    ReplaceWithNop(GetP2BattleMaskClearInstruction(), 6);
}

static void InitKeyBindsDisplay()
{
    // Skip jump from condition that makes only p1 display battle key binds in
    // bind selection menu.
    ReplaceWithNop(GetDisplayBattleKeyBindsInstruction(), 6);

    // Skip error when trying to bind keys for p2.
    ReplaceWithNop(GetKeyBindOtherSideErrorInstruction(), 2);
}

static void InitKeyBinds()
{
    // Initialise our p2 binds with the current player 1 binds.
    memcpy(GInputState.p2BattleKeyBinds, GetBattleKeyBinds(0), BattleBindsSize);
}

static void InitInputState()
{
    GInputState.deviceCount = InputState::DefaultDeviceCount;
    GInputState.deviceList = new RAWINPUTDEVICELIST[InputState::DefaultDeviceCount];
}

extern "C" __declspec(dllexport) unsigned int RunInitThread(void*)
{
    // Prevent re-initialisation if injector run multiple times.
    static bool init = false;
    if (init)
    {
        return 1;
    }
    init = true;
    InitXrdModuleBase();
    InitDetours();
    InitInputManagementInstructions();
    //InitControllerReservation();
    InitKeyBindsDisplay();
    InitKeyBinds();
    InitRawInput();
    InitNotification();
    InitInputState();
    SetNotification(u"Keyboard mod injected");
    return 1;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID lpReserved)
{
    return TRUE;
}
