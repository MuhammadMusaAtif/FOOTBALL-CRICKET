// Cricket & Football Simulation - Windows GUI
// Plain C++ (works even in old C++98 mode) + built-in Windows API. No downloads.
// Compile: g++ sports_gui.cpp -o sports.exe -lgdi32 -mwindows
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <sstream>
#include <string>
#include <vector>
#ifdef _MSC_VER
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "user32.lib")
#endif
using namespace std;

// ---------------- Utilities ----------------
int randInt(int lo, int hi) { return lo + rand() % (hi - lo + 1); }
bool chance(double p) { return rand() / (RAND_MAX + 1.0) < p; }
string str(int n) { ostringstream o; o << n; return o.str(); }

// ---------------- Drawing helpers (Windows GDI) ----------------
HDC dc;
POINT mouse = {0, 0};
bool clicked = false, clickUsed = false;   // one click presses one button

const COLORREF RAYWHITE = RGB(245, 245, 245), BLACK = RGB(0, 0, 0), GOLD = RGB(255, 203, 0),
    DARKGREEN = RGB(0, 117, 44), BEIGE = RGB(211, 176, 131), BROWN = RGB(127, 79, 42),
    BLUE = RGB(0, 121, 241), ORANGE = RGB(255, 161, 0), RED = RGB(230, 41, 55),
    BACKGROUND = RGB(18, 70, 55);

void colours(COLORREF fill, COLORREF edge) {
    SelectObject(dc, GetStockObject(DC_BRUSH));
    SelectObject(dc, GetStockObject(DC_PEN));
    SetDCBrushColor(dc, fill);
    SetDCPenColor(dc, edge);
}
void box(int x, int y, int w, int h, COLORREF fill, COLORREF edge) {
    colours(fill, edge);
    Rectangle(dc, x, y, x + w, y + h);
}
void oval(int x, int y, int rx, int ry, COLORREF fill, COLORREF edge) {
    colours(fill, edge);
    Ellipse(dc, x - rx, y - ry, x + rx, y + ry);
}
void text(const string& s, int x, int y, int w, int size, COLORREF c) {
    HFONT font = CreateFontA(size, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, 0, 0, "Arial");
    HGDIOBJ old = SelectObject(dc, font);
    SetTextColor(dc, c);
    RECT r = {x, y, x + w, y + size + 6};
    DrawTextA(dc, s.c_str(), -1, &r, DT_CENTER | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(dc, old);
    DeleteObject(font);
}
void centerText(const string& s, int y, int size, COLORREF c = RAYWHITE) { text(s, 0, y, 900, size, c); }

bool button(const string& label, int x, int y, int w = 200, int h = 48) {
    RECT r = {x, y, x + w, y + h};
    bool hover = PtInRect(&r, mouse) != 0;
    colours(hover ? GOLD : RAYWHITE, BLACK);
    RoundRect(dc, x, y, x + w, y + h, 14, 14);
    text(label, x, y + h / 2 - 11, w, 20, BLACK);
    if (hover && clicked && !clickUsed) { clickUsed = true; return true; }
    return false;
}
// Row of three choices; returns 1..3 when clicked, else 0
int choose3(const string& a, const string& b, const string& c) {
    int pick = 0;
    if (button(a, 130, 530)) pick = 1;
    if (button(b, 350, 530)) pick = 2;
    if (button(c, 570, 530)) pick = 3;
    return pick;
}

struct Record { string text; int result; };   // 1 win, -1 loss, 0 draw

// ---------------- Base class ----------------
class Match {
protected:
    string player, computer, message;
    vector<Record>& history;
    float t;            // ball animation progress 0..1
    bool animating;

    void animate() { t = 0; animating = true; message = ""; }
    virtual void onAnimationEnd() = 0;
    void tick() {
        if (!animating) return;
        t += 0.025f;
        if (t >= 1) { t = 1; animating = false; onAnimationEnd(); }
    }
    void record(const string& game, const string& score, int mine, int theirs) {
        int res = (mine > theirs) ? 1 : (mine < theirs) ? -1 : 0;
        Record r;
        r.text = game + ": " + player + " vs " + computer + "  " + score +
                 (res > 0 ? "  WIN" : res < 0 ? "  LOSS" : "  DRAW");
        r.result = res;
        history.push_back(r);
    }
public:
    Match(const string& p, const string& c, vector<Record>& h)
        : player(p), computer(c), history(h), t(0), animating(false) {}
    virtual ~Match() {}
    virtual bool frame() = 0;   // draw + input; true = back to menu
};

// ---------------- Cricket ----------------
class Cricket : public Match {
    struct Innings { int runs, wickets, balls; };
    enum Phase { P_TOSS, P_ELECT, P_PLAY, P_BREAK, P_DONE } phase;
    Innings inn[2];
    int current, last;
    bool batting;       // is the human batting now?
    float angle;

    static int bowl(int shot, int delivery) {
        static const double w[3][7] = {{3, 50, 33, 10, 1, 3, 0},
                                       {8, 25, 28, 14, 2, 15, 8},
                                       {18, 14, 14, 8, 1, 24, 21}};
        static const int runs[7] = {-1, 0, 1, 2, 3, 4, 6};
        double p[7], total = 0;
        double wk = delivery == 1 ? 1.0 : delivery == 2 ? 1.2 : 1.6;
        double bd = delivery == 1 ? 1.2 : delivery == 2 ? 0.9 : 0.6;
        for (int i = 0; i < 7; ++i) {
            p[i] = w[shot - 1][i];
            if (i == 0) p[i] *= wk;
            if (i >= 5) p[i] *= bd;
            total += p[i];
        }
        double roll = rand() / (RAND_MAX + 1.0) * total;
        for (int i = 0; i < 7; ++i) { roll -= p[i]; if (roll < 0) return runs[i]; }
        return 0;
    }

    void onAnimationEnd() {
        Innings& in = inn[current];
        ++in.balls;
        if (last < 0) { ++in.wickets; message = "WICKET!"; }
        else {
            in.runs += last;
            message = last == 6 ? "SIX!" : last == 4 ? "FOUR!" : last == 0 ? "Dot ball"
                      : str(last) + (last == 1 ? " run" : " runs");
        }
        bool chased = current == 1 && in.runs > inn[0].runs;
        if (in.balls < 30 && in.wickets < 10 && !chased) return;
        if (current == 0) { phase = P_BREAK; return; }

        phase = P_DONE;
        int mine = inn[batting ? 1 : 0].runs, theirs = inn[batting ? 0 : 1].runs;
        if (mine == theirs) message = "Match tied!";
        else {
            string winner = mine > theirs ? player : computer;
            if (inn[1].runs > inn[0].runs)
                message = winner + " won by " + str(10 - in.wickets) + " wickets!";
            else
                message = winner + " won by " + str(inn[0].runs - inn[1].runs) + " runs!";
        }
        record("Cricket", str(mine) + " - " + str(theirs), mine, theirs);
    }

    void drawField() {
        oval(450, 320, 330, 190, DARKGREEN, RAYWHITE);
        box(420, 220, 60, 200, BEIGE, BEIGE);
        for (int i = -1; i <= 1; ++i) box(448 + i * 10, 395, 4, 25, BROWN, BROWN);
        oval(450, 225, 12, 12, BLUE, BLUE);       // bowler
        oval(430, 385, 12, 12, ORANGE, ORANGE);   // batsman
        float bx = 450, by = 240;
        if (t > 0 && t < 0.5f) by = 240 + 290 * t;
        else if (t >= 0.5f) {
            float k = (t - 0.5f) * 2;
            float reach = last <= 0 ? 0.0f : last >= 6 ? 220.0f : last >= 4 ? 180.0f : last * 40.0f;
            bx = 450 + cos(angle) * reach * k;
            by = 385 + sin(angle) * reach * k * 0.6f + (last < 0 ? 20 * k : 0);
        }
        oval((int)bx, (int)by, 7, 7, RED, RED);
    }

public:
    Cricket(const string& p, const string& c, vector<Record>& h)
        : Match(p, c, h), phase(P_TOSS), current(0), last(0), batting(true), angle(0) {
        for (int i = 0; i < 2; ++i) { inn[i].runs = 0; inn[i].wickets = 0; inn[i].balls = 0; }
    }

    bool frame() {
        tick();
        if (phase == P_TOSS) {
            centerText("Call the toss", 200, 36);
            int call = 0;
            if (button("Heads", 240, 300)) call = 1;
            if (button("Tails", 460, 300)) call = 2;
            if (call) {
                int coin = randInt(1, 2);
                message = coin == 1 ? "Heads! " : "Tails! ";
                if (call == coin) { message += "You won the toss."; phase = P_ELECT; }
                else {
                    batting = chance(0.5);
                    message += computer + " chose to " + (batting ? "bowl." : "bat.");
                    phase = P_PLAY;
                }
            }
            return false;
        }
        if (phase == P_ELECT) {
            centerText(message, 200, 30);
            if (button("Bat first", 240, 300)) { batting = true; phase = P_PLAY; message = ""; }
            if (button("Bowl first", 460, 300)) { batting = false; phase = P_PLAY; message = ""; }
            return false;
        }
        drawField();
        for (int i = 0; i <= current; ++i) {
            bool mine = ((i == current) == batting);
            const Innings& in = inn[i];
            centerText((mine ? player : computer) + "  " + str(in.runs) + "/" + str(in.wickets) +
                       "  (" + str(in.balls / 6) + "." + str(in.balls % 6) + " of 5 overs)",
                       20 + i * 32, 24);
        }
        if (current == 1) centerText("Target: " + str(inn[0].runs + 1), 88, 20, GOLD);
        centerText(message, 125, 32, GOLD);

        if (phase == P_PLAY && !animating) {
            centerText(batting ? "Choose your shot" : "Choose your delivery", 505, 18);
            int pick = batting ? choose3("Deflect", "Drive", "Aggressive")
                               : choose3("Fast", "Spin", "Yorker");
            if (pick) {
                int other = randInt(1, 3);
                last = batting ? bowl(pick, other) : bowl(other, pick);
                angle = randInt(0, 628) / 100.0f;
                animate();
            }
        } else if (phase == P_BREAK) {
            if (button("Start 2nd innings", 340, 530, 220)) {
                current = 1; batting = !batting; phase = P_PLAY; t = 0; message = "";
            }
        } else if (phase == P_DONE) {
            return button("Main menu", 350, 530);
        }
        return false;
    }
};

// ---------------- Football ----------------
class Football : public Match {
    enum Phase { P_BUILD, P_SHOOT, P_DONE } phase;
    int step, goals, against, aim, dive;
    bool attacking, goal;

    void nextPhase() {
        phase = P_BUILD;
        if (++step > 18) {
            phase = P_DONE;
            message = goals > against ? player + " win!" : goals < against ? computer + " win." : "A draw.";
            record("Football", str(goals) + " - " + str(against), goals, against);
            return;
        }
        attacking = chance(0.5);
        if (step == 10) message += "  HALF TIME";
    }
    void onAnimationEnd() {
        if (goal) { if (attacking) ++goals; else ++against; }
        message = goal ? "GOAL!" : "No goal!";
        nextPhase();
    }

    void drawPitch() {
        box(150, 110, 600, 380, DARKGREEN, RAYWHITE);
        box(250, 110, 400, 190, DARKGREEN, RAYWHITE);
        box(300, 130, 300, 90, RAYWHITE, RAYWHITE);       // goal posts
        box(305, 135, 290, 85, DARKGREEN, DARKGREEN);
        int keeperX = (int)(450 + (dive - 2) * 100 * t);
        box(keeperX - 20, 175, 40, 45, ORANGE, ORANGE);
        oval((int)(450 + (aim - 2) * 100 * t), (int)(420 - 240 * t), 12, 12, RAYWHITE, BLACK);
    }

public:
    Football(const string& p, const string& c, vector<Record>& h)
        : Match(p, c, h), phase(P_BUILD), step(1), goals(0), against(0), aim(2), dive(2),
          attacking(chance(0.5)), goal(false) {}

    bool frame() {
        tick();
        drawPitch();
        centerText(player + "  " + str(goals) + " - " + str(against) + "  " + computer, 20, 32);
        centerText(phase == P_DONE ? string("Full time") : str(step * 5) + "'", 60, 22, GOLD);
        centerText(message, 450, 24, GOLD);

        if (phase == P_DONE) return button("Main menu", 350, 530);
        if (animating) return false;

        if (phase == P_BUILD) {
            centerText(attacking ? "You have the ball. Pick an attack" : computer + " attack. Pick a defence",
                       505, 18);
            int pick = attacking ? choose3("Short passing", "Long ball", "Wing play")
                                 : choose3("High press", "Deep line", "Balanced");
            if (pick) {
                t = 0;
                bool read = (pick == randInt(1, 3));   // matching choices counter the attack
                if (chance(read ? 0.25 : 0.55)) {
                    phase = P_SHOOT;
                    message = attacking ? "You have a shot!" : computer + " are shooting!";
                } else {
                    message = "The attack breaks down.";
                    nextPhase();
                }
            }
        } else {
            centerText(attacking ? "Aim your shot" : "Choose where to dive", 505, 18);
            int pick = choose3("Left", "Centre", "Right");
            if (pick) {
                aim = attacking ? pick : randInt(1, 3);
                dive = attacking ? randInt(1, 3) : pick;
                goal = chance(aim == dive ? 0.15 : 0.85);
                animate();
            }
        }
        return false;
    }
};

// ---------------- App: menus and screens ----------------
class App {
    enum Screen { S_MENU, S_TEAMS, S_PLAYING, S_HISTORY } screen;
    bool cricket;
    Match* match;
    vector<Record> history;
public:
    App() : screen(S_MENU), cricket(true), match(0) {}
    ~App() { delete match; }

    void endMatch() { delete match; match = 0; screen = S_MENU; }

    void frame() {
        if (screen == S_MENU) {
            centerText("Cricket & Football", 100, 48);
            if (button("Play cricket", 325, 220, 250)) { cricket = true; screen = S_TEAMS; }
            else if (button("Play football", 325, 290, 250)) { cricket = false; screen = S_TEAMS; }
            else if (button("Match history", 325, 360, 250)) screen = S_HISTORY;
        } else if (screen == S_TEAMS) {
            const char* cr[6] = {"Pakistan", "India", "Australia", "England", "South Africa", "New Zealand"};
            const char* fb[6] = {"Brazil", "Argentina", "Germany", "Spain", "France", "Portugal"};
            const char** teams = cricket ? cr : fb;
            centerText("Select your team", 100, 36);
            for (int i = 0; i < 6; ++i) {
                if (!button(teams[i], 230 + (i % 2) * 240, 200 + (i / 2) * 70)) continue;
                int o;
                do { o = randInt(0, 5); } while (o == i);
                if (cricket) match = new Cricket(teams[i], teams[o], history);
                else match = new Football(teams[i], teams[o], history);
                screen = S_PLAYING;
            }
            if (button("Back", 350, 450)) screen = S_MENU;
        } else if (screen == S_PLAYING) {
            bool done = match->frame();
            if (button("Quit", 10, 10, 80, 32) || done) endMatch();
        } else {
            centerText("Match history", 40, 36);
            if (history.empty()) centerText("No matches yet. Play one!", 200, 22);
            int w = 0, l = 0, d = 0;
            for (size_t i = 0; i < history.size(); ++i) {
                if (history[i].result > 0) ++w; else if (history[i].result < 0) ++l; else ++d;
            }
            int first = history.size() > 12 ? (int)history.size() - 12 : 0;   // latest 12
            for (int i = first; i < (int)history.size(); ++i)
                centerText(history[i].text, 100 + (i - first) * 30, 20);
            centerText("Won " + str(w) + "   Lost " + str(l) + "   Drawn " + str(d), 480, 22, GOLD);
            if (button("Back", 350, 530)) screen = S_MENU;
        }
    }
};

// ---------------- Window ----------------
App app;

LRESULT CALLBACK windowProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_MOUSEMOVE:
    case WM_LBUTTONUP:
        mouse.x = (short)LOWORD(lp);
        mouse.y = (short)HIWORD(lp);
        if (msg == WM_LBUTTONUP) { clicked = true; InvalidateRect(hwnd, 0, FALSE); UpdateWindow(hwnd); }
        return 0;
    case WM_TIMER:
        InvalidateRect(hwnd, 0, FALSE);
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC screen = BeginPaint(hwnd, &ps);
        dc = CreateCompatibleDC(screen);
        HBITMAP bmp = CreateCompatibleBitmap(screen, 900, 600);
        HGDIOBJ old = SelectObject(dc, bmp);
        SetBkMode(dc, TRANSPARENT);
        box(0, 0, 900, 600, BACKGROUND, BACKGROUND);
        clickUsed = false;
        app.frame();
        clicked = false;
        BitBlt(screen, 0, 0, 900, 600, dc, 0, 0, SRCCOPY);
        SelectObject(dc, old);
        DeleteObject(bmp);
        DeleteDC(dc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

int main() {
    srand((unsigned)time(0));
    WNDCLASSA wc = {};
    wc.lpfnWndProc = windowProc;
    wc.hInstance = GetModuleHandleA(0);
    wc.lpszClassName = "SportsGame";
    wc.hCursor = LoadCursor(0, IDC_ARROW);
    RegisterClassA(&wc);

    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT r = {0, 0, 900, 600};
    AdjustWindowRect(&r, style, FALSE);
    HWND hwnd = CreateWindowA("SportsGame", "Cricket & Football Simulation", style,
                              CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top,
                              0, 0, wc.hInstance, 0);
    ShowWindow(hwnd, SW_SHOW);
    SetTimer(hwnd, 1, 16, 0);

    MSG msg;
    while (GetMessageA(&msg, 0, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return 0;
}