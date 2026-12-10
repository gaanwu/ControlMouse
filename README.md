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
    (e.g. Teams / Slack presence). After 3 minutes idle, the cursor
    moves to a random point inside the screen, slowly (6-12 seconds)
    along a curved path, using `SendInput`. No clicks.
  - Any real mouse movement aborts a move immediately, and the
    cursor is left where you put it. Press Esc or Ctrl+C to stop;
    the normal power policy is restored on exit.

  See `controlMouse.cpp` for the tuning constants
  (`kIdleThresholdMs`, `kMarginPx`, etc.).

# Re-build the project
  This project is developed by using MS Visual Studio 2019. and you can get it from the link https://visualstudio.microsoft.com

----------------------------------------------------------------------------------------------------------------------------------------
# 功能簡述
  這是一個很簡單的 win32 console mode 程式，v2.0 改用媒體播放器的做法
  來防止待機／睡眠。

  - 用 `SetThreadExecutionState(ES_CONTINUOUS | ES_SYSTEM_REQUIRED |
    ES_DISPLAY_REQUIRED)` 讓 Windows 不要關螢幕、不要睡眠，
    這部分完全不需要動滑鼠。
  - 滑鼠移動只是為了讓看「最後輸入時間」的程式（例如 Teams）
    覺得你還在。閒置滿 3 分鐘後，才會用 `SendInput` 在螢幕內
    隨機選一點，花 6-12 秒沿著彎曲路徑慢慢移過去，不點滑鼠。
  - 你一動滑鼠，移動就立刻中斷，游標留在你放的位置，不會被搶走。
    按 Esc 或 Ctrl+C 可以停止，結束時會恢復原本的電源設定。

  詳細的參數（閒置多久才動、邊距多少等）請看 `controlMouse.cpp`
  上方的 tuning 區段。
# 重新建置ControlMouse專案
  這個專案是用 MS Visual Studio 2019開發的。有興趣研究的人可以參考一下這個網址 https://visualstudio.microsoft.com
