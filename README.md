# ControlMouse ver 2.0
--------------------------
# Description
  This is a simple Win32 console application. It keeps Windows awake
  the way media players do, and only moves the mouse when you have
  really been idle for a while.

  - Sleep and display-off are prevented with
    `SetThreadExecutionState(ES_CONTINUOUS | ES_SYSTEM_REQUIRED |
    ES_DISPLAY_REQUIRED)`. No mouse movement is needed for that.
  - Mouse movement is only for apps that watch "last input"
    (e.g. Teams / Slack presence). By default (no argument) the
    program takes over the mouse immediately on start and keeps
    moving: as soon as one random move finishes, it picks another
    random point and moves again, with no waiting in between.
    Each move is slow (6-12 seconds) along a curved path, using
    `SendInput`. No clicks. If you move the mouse, the current
    move aborts at once and the program goes back to normal mode;
    a new takeover round starts after 1.5 minutes idle. Run
    `controlMouse.exe 5` to wait 5 minutes idle before the first
    round instead (any number of minutes, 0-1440).
  - Any real mouse movement aborts a move immediately, and the
    cursor is left where you put it. Press Esc or Ctrl+C to stop;
    the normal power policy is restored on exit.

  See `controlMouse.cpp` for the tuning constants
  (`kIdleThresholdMs`, `kMarginPx`, etc.).

# Re-build the project
  This project is developed by using MS Visual Studio 2019. and you can get it from the link https://visualstudio.microsoft.com

  ## VS Code (general Windows build, no full Visual Studio needed)
  VS Code 本身只是編輯器，沒有編譯器，.sln 也打不開。
  所以 v2.0 改成更通用的建置方式，任選一種編譯器即可：

  1. 先裝一個編譯器（擇一）：
     - Visual Studio Build Tools（只有 C++ 建置工具，不用裝完整 VS）：
       https://visualstudio.microsoft.com/downloads/#build-tools-for-visual-studio-2022
       安裝時勾選「使用 C++ 的桌面開發」。
     - 或 MinGW-w64（MSYS2）：`pacman -S mingw-w64-x86_64-gcc`
     - 或 LLVM Clang for Windows。
  2. 在 VS Code 裡打開這個資料夾，裝好 C/C++ 擴充套件。
  3. 最簡單：直接雙擊執行 `build.bat`，它會自動找 cl.exe / g++.exe / clang++.exe，
     建出 `controlMouse.exe`，再執行它。
  4. 或在 VS Code 按 Ctrl+Shift+B（建置），再按 F5（執行）。
     已經附好 `.vscode/tasks.json` 和 `.vscode/launch.json`。
  5. 或用 CMake（需要 CMake + 上面任一編譯器）：
     ```
     cmake -S . -B build
     cmake --build build --config Release
     ```
     MSVC 的 exe 在 `build\Release\controlMouse.exe`，
     MinGW / Clang 的在 `build\controlMouse.exe`。

  程式本身是標準 C++17 + Win32 API，沒有用到 MSVC 專屬語法，
  所以 MSVC、MinGW、Clang 都能編。`controlMouse.cpp` 開頭已定義
  `WINVER / _WIN32_WINNT = 0x0601`，MinGW 也能用 `GetTickCount64`。

----------------------------------------------------------------------------------------------------------------------------------------
# 功能簡述
  這是一個很簡單的 win32 console mode 程式，v2.0 改用媒體播放器的做法
  來防止待機／睡眠。

  - 用 `SetThreadExecutionState(ES_CONTINUOUS | ES_SYSTEM_REQUIRED |
    ES_DISPLAY_REQUIRED)` 讓 Windows 不要關螢幕、不要睡眠，
    這部分完全不需要動滑鼠。
  - 滑鼠移動只是為了讓看「最後輸入時間」的程式（例如 Teams）
    覺得你還在。不帶參數（預設 0）時，一啟動就立刻接管滑鼠，
    而且不會停：移到第一個點之後，馬上再挑一個隨機點繼續走，
    中間不等待，一直到你動滑鼠才中斷、回到正常模式，之後
    每輪要閒置滿 1 分半鐘才會再開始新一輪接管。每次移動都是
    花 6-12 秒沿著彎曲路徑慢慢移過去，不點滑鼠。想等久一點
    再開始第一次接管，就帶分鐘數，例如 `controlMouse.exe 5`
    就是閒置 5 分鐘後才第一次動，之後一樣是每輪 1 分半鐘。
  - 你一動滑鼠，移動就立刻中斷，游標留在你放的位置，不會被搶走。
    按 Esc 或 Ctrl+C 可以停止，結束時會恢復原本的電源設定。

  詳細的參數（閒置多久才動、邊距多少等）請看 `controlMouse.cpp`
  上方的 tuning 區段。
# 重新建置ControlMouse專案
  這個專案是用 MS Visual Studio 2019開發的。有興趣研究的人可以參考一下這個網址 https://visualstudio.microsoft.com
