// controlMouse.cpp : v2.0
// Keep Windows awake the way media players do, and only jiggle the
// mouse when the user has really been idle for a while.
//
// Usage: controlMouse.exe [idle_minutes]
//   - No argument (default 0): take over the mouse immediately on
//     start, and keep moving: as soon as one random move finishes,
//     pick another random point and move again, with no waiting
//     in between. This is takeover mode. If the user moves the
//     mouse, the current move aborts at once and the program goes
//     back to normal mode; from then on it only starts a new
//     takeover round after 1.5 minutes idle, as below.
//   - controlMouse.exe 5: wait until 5 minutes idle before the
//     first takeover round; after that, a new round starts after
//     1.5 minutes idle. Each round moves continuously until the
//     user moves the mouse.
//   - Any other value is minutes (0 or more). Invalid / negative
//     values print usage and exit.
//
//  - Sleep / display-off are prevented with SetThreadExecutionState
//    (ES_CONTINUOUS | ES_SYSTEM_REQUIRED | ES_DISPLAY_REQUIRED).
//    No mouse movement is needed for that part.
//  - Mouse movement exists only for apps that watch "last input"
//    (e.g. Teams / Slack presence). It uses SendInput, not
//    SetCursorPos, picks a random point inside the (virtual) screen,
//    and moves there slowly along a curved path over 6-12 seconds.
//  - No clicks. A click on a random point can select text, follow a
//    link, or open a context menu.
//  - Any real user input aborts a move immediately, and the cursor
//    is left where the user put it (never yanked to the target).
//  - Press Esc in the console window, or Ctrl+C, to stop cleanly
//    and restore the normal power policy.

// GetTickCount64 / GetLastInputInfo need Windows Vista+.
// Define this before <windows.h> so MinGW-w64 (which defaults to an
// older target) also exposes them. MSVC is unaffected.
#ifndef WINVER
#define WINVER 0x0601
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif

#include <windows.h>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <random>

// ---------------------------------------------------------------- tuning
static const DWORD kIdleThresholdMs = 90000;   // 1.5 min idle between rounds
static const DWORD kPollMs          = 5000;    // how often to check idle
static const DWORD kKeepAwakeMs     = 60000;   // re-assert execution state
static const int   kMarginPx        = 100;     // keep target away from edges
static const int   kAbortPx         = 15;      // user moved this far = abort
// ------------------------------------------------------------------------

static volatile bool g_stop = false;

static BOOL WINAPI CtrlHandler(DWORD type)
{
    if (type == CTRL_C_EVENT || type == CTRL_CLOSE_EVENT ||
        type == CTRL_BREAK_EVENT) {
        g_stop = true;
        return TRUE;
    }
    return FALSE;
}

static void RestorePowerPolicy()
{
    // ES_CONTINUOUS alone clears the request.
    SetThreadExecutionState(ES_CONTINUOUS);
}

static void HoldAwake()
{
    SetThreadExecutionState(ES_CONTINUOUS | ES_SYSTEM_REQUIRED |
                            ES_DISPLAY_REQUIRED);
}

// Milliseconds since the last real-or-injected input event.
static ULONGLONG IdleMs()
{
    LASTINPUTINFO info = {};
    info.cbSize = sizeof(info);
    if (!GetLastInputInfo(&info)) {
        return 0;
    }
    // dwTime is a GetTickCount() value; GetTickCount64() shares its epoch.
    return GetTickCount64() - static_cast<ULONGLONG>(info.dwTime);
}

static double EaseInOut(double t)
{
    // Cubic ease-in-out: slow start, faster middle, slow arrival.
    if (t < 0.5) {
        return 4.0 * t * t * t;
    }
    const double u = -2.0 * t + 2.0;
    return 1.0 - (u * u * u) / 2.0;
}

static void SendMouseAbsolute(int x, int y)
{
    const int vx = GetSystemMetrics(SM_XVIRTUALSCREEN);
    const int vy = GetSystemMetrics(SM_YVIRTUALSCREEN);
    const int vw = GetSystemMetrics(SM_CXVIRTUALSCREEN);
    const int vh = GetSystemMetrics(SM_CYVIRTUALSCREEN);
    if (vw <= 1 || vh <= 1) {
        return;
    }
    INPUT input = {};
    input.type = INPUT_MOUSE;
    input.mi.dwFlags = MOUSEEVENTF_MOVE | MOUSEEVENTF_ABSOLUTE;
    input.mi.dx = static_cast<LONG>((static_cast<double>(x - vx) * 65535.0) /
                                    static_cast<double>(vw - 1));
    input.mi.dy = static_cast<LONG>((static_cast<double>(y - vy) * 65535.0) /
                                    static_cast<double>(vh - 1));
    SendInput(1, &input, sizeof(input));
}

static bool UserTookOver(int expectedX, int expectedY)
{
    POINT p = {};
    if (!GetCursorPos(&p)) {
        return false;
    }
    const int dx = p.x - expectedX;
    const int dy = p.y - expectedY;
    return (dx * dx + dy * dy) > (kAbortPx * kAbortPx);
}

// Move from the current cursor position to a random on-screen point
// along a quadratic Bezier curve. Returns false if the user moved
// the mouse (or pressed Esc) mid-move, so the caller can stop.
static bool MoveToRandomPoint(std::mt19937& rng)
{
    const int vx = GetSystemMetrics(SM_XVIRTUALSCREEN);
    const int vy = GetSystemMetrics(SM_YVIRTUALSCREEN);
    const int vw = GetSystemMetrics(SM_CXVIRTUALSCREEN);
    const int vh = GetSystemMetrics(SM_CYVIRTUALSCREEN);
    if (vw <= 2 * kMarginPx || vh <= 2 * kMarginPx) {
        return false;
    }

    POINT start = {};
    if (!GetCursorPos(&start)) {
        return false;
    }

    std::uniform_int_distribution<int> distX(vx + kMarginPx,
                                             vx + vw - kMarginPx);
    std::uniform_int_distribution<int> distY(vy + kMarginPx,
                                             vy + vh - kMarginPx);
    std::uniform_int_distribution<int> distMs(6000, 12000);
    std::uniform_real_distribution<double> distBend(-100.0, 100.0);

    int targetX = distX(rng);
    int targetY = distY(rng);
    // Avoid a pointless tiny hop: retry a few times for some distance.
    for (int i = 0; i < 5; i++) {
        const int dx = targetX - start.x;
        const int dy = targetY - start.y;
        if (dx * dx + dy * dy >= 200 * 200) {
            break;
        }
        targetX = distX(rng);
        targetY = distY(rng);
    }

    // Bezier control point: midpoint pushed sideways by a random
    // amount, so the path curves instead of being a straight line.
    const double midX = (start.x + targetX) / 2.0;
    const double midY = (start.y + targetY) / 2.0;
    double dirX = static_cast<double>(targetX - start.x);
    double dirY = static_cast<double>(targetY - start.y);
    const double len = std::sqrt(dirX * dirX + dirY * dirY);
    if (len < 1.0) {
        return false;
    }
    dirX /= len;
    dirY /= len;
    const double bend = distBend(rng);
    const double ctrlX = midX + (-dirY * bend);
    const double ctrlY = midY + (dirX * bend);

    const int durationMs = distMs(rng);
    const int stepMs = 50;
    const int steps = durationMs / stepMs;
    std::cout << "Idle move: (" << start.x << ", " << start.y << ") -> ("
              << targetX << ", " << targetY << ") over "
              << (durationMs / 1000.0) << "s\n";

    int lastX = start.x;
    int lastY = start.y;
    for (int i = 1; i <= steps; i++) {
        if (g_stop) {
            return false;
        }
        if ((GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0) {
            std::cout << "Esc pressed, stopping.\n";
            g_stop = true;
            return false;
        }
        // The user moved the mouse since our last step: abort and
        // leave the cursor exactly where they put it.
        if (UserTookOver(lastX, lastY)) {
            std::cout << "User moved the mouse, move aborted.\n";
            return false;
        }
        const double t = static_cast<double>(i) / steps;
        const double e = EaseInOut(t);
        // Quadratic Bezier at parameter e.
        const double u = 1.0 - e;
        const double x = u * u * start.x + 2.0 * u * e * ctrlX + e * e * targetX;
        const double y = u * u * start.y + 2.0 * u * e * ctrlY + e * e * targetY;
        lastX = static_cast<int>(std::lround(x));
        lastY = static_cast<int>(std::lround(y));
        SendMouseAbsolute(lastX, lastY);
        Sleep(stepMs);
    }
    return true;
}

int main(int argc, char* argv[])
{
    // First-round idle threshold, in minutes. Default 0 = take
    // over immediately on start. After the first round (ended by
    // the user moving the mouse), a new round starts after
    // kIdleThresholdMs idle.
    DWORD firstIdleThresholdMs = 0;
    if (argc >= 2) {
        char* end = nullptr;
        const long minutes = std::strtol(argv[1], &end, 10);
        if (argc > 2 || end == argv[1] || *end != '\0' || minutes < 0 ||
            minutes > 1440) {
            std::cerr << "Usage: controlMouse.exe [idle_minutes]\n"
                      << "  idle_minutes: 0 (default) = move immediately,\n"
                      << "  otherwise wait that many minutes idle before\n"
                      << "  the first takeover round. After that, a new\n"
                      << "  round starts after 1.5 minutes idle.\n";
            return 1;
        }
        firstIdleThresholdMs =
            static_cast<DWORD>(minutes) * 60 * 1000;
    }

    std::random_device rd;
    std::mt19937 rng(rd());

    SetConsoleCtrlHandler(CtrlHandler, TRUE);
    HoldAwake();
    std::cout << "ControlMouse v2.0 started.\n"
              << "Holding display + system awake "
                 "(SetThreadExecutionState).\n";
    if (firstIdleThresholdMs == 0) {
        std::cout << "First move: immediately (no argument = 0).\n"
                  << "Move the mouse to abort it and go back to\n"
                  << "normal mode.\n";
    } else {
        std::cout << "First move: after "
                  << (firstIdleThresholdMs / 60000)
                  << " min idle.\n";
    }
    std::cout << "After the first round, a new takeover round\n"
              << "starts after "
              << (kIdleThresholdMs / 60000.0) << " min idle, "
              << "and moves continuously until you move the mouse.\n"
              << "Press Esc or Ctrl+C to stop.\n";

    bool firstRoundDone = false;
    ULONGLONG lastKeepAwakeMs = GetTickCount64();
    while (!g_stop) {
        if ((GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0) {
            std::cout << "Esc pressed, stopping.\n";
            break;
        }

        const ULONGLONG now = GetTickCount64();
        if (now - lastKeepAwakeMs >= kKeepAwakeMs) {
            HoldAwake();
            lastKeepAwakeMs = now;
        }

        const bool firstRoundDue =
            !firstRoundDone &&
            (firstIdleThresholdMs == 0 ||
             IdleMs() >= firstIdleThresholdMs);
        const bool nextRoundDue =
            firstRoundDone && IdleMs() >= kIdleThresholdMs;
        if (firstRoundDue || nextRoundDue) {
            // Takeover round: move continuously, one random point
            // after another, with no idle wait in between. The
            // round ends only when the user moves the mouse (or
            // presses Esc / Ctrl+C), which aborts the current move.
            // A completed move returns true, so loop again at once;
            // an aborted move returns false and ends the round.
            while (!g_stop && MoveToRandomPoint(rng)) {
                // No Sleep / idle wait here: takeover mode means
                // keep moving. The move itself takes 6-12 seconds.
            }
            firstRoundDone = true;
            // After a round (completed moves + one abort), wait for
            // fresh idle time to build up again. Polling below will
            // naturally do this, because any injected move resets
            // GetLastInputInfo, and a user abort counts as input.
        }

        // Sleep in small slices so Esc / Ctrl+C responds promptly.
        for (DWORD slept = 0; slept < kPollMs && !g_stop; slept += 250) {
            Sleep(250);
        }
    }

    RestorePowerPolicy();
    std::cout << "ControlMouse stopped, power policy restored.\n";
    return 0;
}
