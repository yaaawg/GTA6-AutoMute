# AutoMute – Mute on Alt-Tab

**[Download AutoMute 1.0.0 (ZIP)](https://github.com/yaaawg/GTA6-AutoMute/raw/refs/heads/main/AutoMute-1.0.0.zip)**

![GTA VI AutoMute — Tab out = mute](AutoMute-thumbnail.png)

Alt-Tab or click another window to mute GTA VI. Switch back to restore the game audio. AutoMute leaves your volume sliders alone and unmutes each new game audio session on first focus, even if you closed the previous game while tabbed out. Manual mutes after that are respected for that session.

The DLL starts with VODKA and runs inside the game process. No hotkeys, separate app, VISE or TrueKeys required. Tested on Windows x64 with VODKA 0.9.2.

## Installation

1. Close the game and extract AutoMute-1.0.0.zip.
2. Copy only AutoMute.dll into the mods folder beside vodka.exe.
3. Launch as usual. Once the game has focus, switch to another app and back to try it.

To uninstall, close the game and remove AutoMute.dll from the mods folder. Use only one automatic game mute feature at a time.

![Game focused, tab out to mute, tab back in to restore audio](AutoMute-how-it-works.png)

## Behaviour

AutoMute checks focus every 75 ms and rescans active Windows audio outputs about every 750 ms while away. It only mutes active audio sessions owned by the host process. Audio from separate processes can continue playing.

## Building

From an x64 Visual Studio 2022 developer prompt with the Windows SDK, run build.cmd. The optional test uses a silent Windows audio session.

Created by yaaawg with AI assistance.


