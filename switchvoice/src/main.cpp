#include <windows.h>
#include <iostream>
#include "audio_engine.h"
#include "gui.h"

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
                   LPSTR lpCmdLine, int nCmdShow) {
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    AudioEngine audioEngine;

    if (!audioEngine.initialize(44100, 1, 10)) {
        MessageBox(nullptr, L"Failed to initialize audio engine", L"Error", MB_OK | MB_ICONERROR);
        return 1;
    }

    Gui gui(hInstance);
    gui.setAudioEngine(&audioEngine);

    if (!gui.create(900, 600)) {
        MessageBox(nullptr, L"Failed to create GUI", L"Error", MB_OK | MB_ICONERROR);
        audioEngine.shutdown();
        return 1;
    }

    gui.show(nCmdShow);
    gui.run();

    audioEngine.shutdown();
    return 0;
}
