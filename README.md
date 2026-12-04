# Xrd Keyboard Mod
[Video explanation/demonstration](https://www.youtube.com/watch?v=pPEavK05vaA)


This mod adds functionality to the PC version of Guilty Gear Xrd Rev 2 to allow independently registering two keyboards and using them for different players in local versus.

It solves the following issues present in the un-modded version of Xrd:
- With one keyboard and one controller connected it is not possible to play local versus mode as they both register as player 1
- It is not possible to have two players with separate keyboards play against each other in local versus as all keyboards are considered the same input device.

## Using the mod
### Injection
- Grab the latest build from releases and unzip it.
- Open Guilty Gear Xrd.
- Run GGXrdKeyboardModInjector.exe

To automatically inject the mod when starting the game you can follow the [same steps as the replay takeover mod](https://github.com/ibrow19/GGXrdReplayTakeover#automatic-injection). You will probably need to do this to get the mod to work on Linux.

### Controls
After the mod is active, a keyboard must be registered before it is used (there is no concept of a "main" keyboard that the game can automatically detect)
- Enter - Register a keyboard
- Hold Esc - unregister a keyboard
- Ctrl + Enter - swap a keyboard between player 1 and player 2 (only available when only one keyboard is connected)

### Key binds
In battle key binds for each keyboard can be selected independently from the "Button Settings (Battle)" menu anywhere you can access it (settings, versus screen, pause menu).

For menu navigation, both keyboards use whatever binds are configured for player 1 in "Button Settings (Menu)".

### Examples
When injecting you will get the following message to confirm successful injection:
<img width="2560" height="1440" alt="image" src="https://github.com/user-attachments/assets/99f24658-54ba-47f7-9dcf-315c8262cf36" />

When registering a keyboard, unregistering a keyboard, or swapping a keyboard between players you will get a message similar to this to confirm the action:
<img width="2558" height="1440" alt="image" src="https://github.com/user-attachments/assets/67396a22-87ca-41c7-bb32-9fc67dfaa136" />

## Known Issues
- The ability to register multiple keyboards currently does not work on Linux due to an issue with how Proton handles the windows RawInput API that the mod uses.
