#include "raylib.h"
#include "ui.h"
#include "recording.h"
#include "note_io.h"
#include "wav_recording.h"
#define RX 220
#define RY 60
#define RW 560
#define RH 28
#define BAR_COLOR BLACK

int CurrentKey = -1;

static double pressedUntil[13] = { 0 };
static const int whiteNote[7] = { 0, 2, 4, 5, 7, 9, 11 };
static const int blackNote[7] = { 1, 3, -1, 6, 8, 10, -1 };
static const char *whiteName[7] = { "C", "D", "E", "F", "G", "A", "B" };
static const char *noteName[12] = { "C4", "C#4", "D4", "D#4", "E4", "F4", "F#4", "G4", "G#4", "A4", "A#4", "B4" };
static const int isSharp[12] = { 0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0 };
static bool showHelp = false;
static const char *helpText[5] = {
    "R : Start / Stop recording, P : Start / Stop playback",
    "A S D F G H J : White keys",
    "W E T Y U : Black keys",
    "F1 : Close this help",
    "V: Export recording to WAV file"
};

void UIInput(bool PressedKeys[Key_Count])
{
    if (PressedKeys[13]) {
        if (IsRecording()) RecordingStop();
        else RecordingStart();
    }
    if (PressedKeys[14]) {
        if (IsPlayBack()) PlayBackStop();
        else PlayBackStart();
    }
    if (IsPlayBack()) {
        for (int i = 0; i < Note_Count; i++) {
            PressedKeys[i] = false;
            pressedUntil[i] = 0.0;
        }
    return;
    }

    if (PressedKeys[15]) {
        if (!IsRecording() && !IsPlayBack() && RecordingGetCount() > 0) {
            if (SaveRecordingWithUniqueName()) TraceLog(LOG_INFO, "WAV exported succsessfully");
            else TraceLog(LOG_ERROR, "WAV export failes!");
        }
        else TraceLog(LOG_WARNING, "Stop recording and playback before saving!");
    }

    for (int i = 0; i < Note_Count; i++) {
        if (PressedKeys[i]) {
            pressedUntil[i] = GetTime() + 0.2;
        }
    }
}

static void DrawNoteGrid(void)
{
    for (int n = 0; n < 12; n++)
    {
        int y = RY + (11 - n) * RH;

        Color rowColor = WHITE;
        if (isSharp[n])
        {
            rowColor = LIGHTGRAY;
        }

        DrawRectangle(RX, y, RW, RH, rowColor);
        DrawRectangleLines(RX, y, RW, RH, GRAY);
        DrawText(noteName[n], RX - 50, y + (RH - 14) / 2, 14, BLACK);
    }
}

static void DrawNoteBar(int note, double ts, double te, double N)
{
    if (N <= 0 || note < 0 || note > 11)
    {
        return;
    }

    int x = RX + (int)(RW / N * ts);
    int w = (int)(RW / N * (te - ts));
    if (w < 2)
    {
        w = 2;
    }
    if (x + w > RX + RW)
    {
        w = RX + RW - x;
    }
    if (w <= 0)
    {
        return;
    }

    int y = RY + (11 - note) * RH;
    DrawRectangle(x, y, w, RH, BAR_COLOR);
}

static void DrawRecordedBars(void)
{
    int count = RecordingGetCount();
    if (IsRecording() || count <= 0)
    {
        return;
    }

    const NoteEvent *ev = RecordingGetEvents();
    double N = RecordingGetTotalTime();
    double baseTime = ev[0].time;
    double span = N - baseTime;
    if (span <= 0)
    {
        span = N;
        baseTime = 0.0;
    }
    if (span <= 0)
    {
        return;
    }

    for (int i = 0; i < count; i++)
    {
        double ts = ev[i].time - baseTime;
        double te = (ev[i].time + ev[i].duration) - baseTime;

        if (i == count - 1 && ev[i].duration <= 0)
        {
            te = span;
        }
        if (ts < 0)
        {
            ts = 0;
        }
        if (te > span)
        {
            te = span;
        }

        DrawNoteBar(ev[i].note, ts, te, span);
    }
}

void DrawRecording(void)
{
    if (IsRecording()) DrawText("Recording", 100, 0, 30, RED);
}

void DrawPlayBack(void)
{
    if (IsPlayBack()) DrawText("Playing", 250, 0, 30, GREEN);
}

static void DrawHelp(void)
{
    if (IsKeyPressed(KEY_F1))
    {
        showHelp = !showHelp;
    }

    if (!showHelp)
    {
        return;
    }

    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), WHITE);
    DrawText("Help", 100, 80, 40, BLACK);
    for (int i = 0; i < 5; i++)
    {
        DrawText(helpText[i], 100, 160 + i * 50, 28, BLACK);
    }
}

void DrawPianoUI(void)
{
    DrawNoteGrid();
    DrawRecordedBars();

    int startX = RX;
    int startY = 400;
    int keyWidth = 80;
    int keyHeight = 200;

    for (int i = 0; i < 7; i++)
    {
        int x = startX + i * keyWidth;

        Color keyColor = WHITE;
        if (GetTime() < pressedUntil[whiteNote[i]])
        {
            keyColor = SKYBLUE;
        }

        DrawRectangle(x, startY, keyWidth, keyHeight, keyColor);
        DrawRectangleLines(x, startY, keyWidth, keyHeight, BLACK);

        int textWidth = MeasureText(whiteName[i], 24);
        DrawText(whiteName[i], x + (keyWidth - textWidth) / 2, startY + keyHeight - 40, 24, BLACK);
    }

    int blackWidth = 40;
    int blackHeight = 100;

    for (int i = 0; i < 7; i++)
    {
        if (blackNote[i] != -1)
        {
            int x = startX + (i + 1) * keyWidth - blackWidth / 2;

            Color blackColor = BLACK;
            if (GetTime() < pressedUntil[blackNote[i]])
            {
                blackColor = BLUE;
            }

            DrawRectangle(x, startY, blackWidth, blackHeight, blackColor);
        }
    }

    DrawHelp();
}