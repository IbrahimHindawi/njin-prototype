#define UNICODE
#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <xinput.h>
#include <tchar.h>

#define _CONSOLE

#define CORE_IMPL
#include <core.h>

#define internal static
#define local_persist static
#define global static

// #include "vec3.h"

// #define HKARRAY_IMPL
// #include <hkArray.h>

// #define HKNODE_IMPL
// #include <hkNode.h>

// #define HKLIST_IMPL
// #include <hkList.h>

// #define HKBINODE_IMPL
// #include <hkBiNode.h>
 
// #define HKDLIST_IMPL
// #include <hkDList.h>

// #define HKQUEUE_IMPL
// #include <hkQueue.h>
 
// #define HKSTACK_IMPL
// #include <hkStack.h>

#define X_INPUT_GET_STATE(name) DWORD WINAPI name(DWORD dwUserIndex, XINPUT_STATE* pState)
typedef X_INPUT_GET_STATE(x_input_get_state);
X_INPUT_GET_STATE(XInputGetStateStub) { return 0; }
global x_input_get_state *XInputGetState_ = XInputGetStateStub;
#define XInputGetState XInputGetState_

#define X_INPUT_SET_STATE(name) DWORD WINAPI name(DWORD dwUserIndex, XINPUT_VIBRATION* pVibration)
typedef X_INPUT_SET_STATE(x_input_set_state);
X_INPUT_SET_STATE(XInputSetStateStub) { return 0; }
global x_input_set_state *XInputSetState_ = XInputSetStateStub;
#define XInputSetState XInputSetState_

internal void loadXInput(void) {
    HMODULE XInputLibrary = LoadLibrary(TEXT("xinput1_4.dll"));
    if (XInputLibrary) {
        XInputGetState = (x_input_get_state *)GetProcAddress(XInputLibrary, "XInputGetState");
        XInputSetState = (x_input_set_state *)GetProcAddress(XInputLibrary, "XInputSetState");
    }
}

global bool running = false;

TCHAR szAppName[] = TEXT("njin");

LRESULT CALLBACK Win32Proc(HWND, UINT, WPARAM, LPARAM);

#ifdef _CONSOLE
int main(int argc, char* argv[]) {
#else
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR szCmdLine, int nShowCmd) {
#endif
    loadXInput();
	printf("njin initialized\n");
	int cxScreen = GetSystemMetrics(SM_CXSCREEN);
	int cyScreen = GetSystemMetrics(SM_CYSCREEN);
	HWND window_handle;
    MSG message = {0};
#ifdef _CONSOLE
	HINSTANCE hInstance = GetModuleHandle(NULL);
	int nShowCmd = 10;
#endif
	WNDCLASS wndclass = {0};
	wndclass.style = CS_HREDRAW | CS_VREDRAW;
	wndclass.lpfnWndProc = Win32Proc;
	wndclass.cbClsExtra = 0;
	wndclass.cbWndExtra = 0;
	wndclass.hInstance = hInstance;
	wndclass.hIcon = LoadIcon(NULL, IDI_APPLICATION);
	wndclass.hCursor = LoadCursor(NULL, IDC_ARROW);
	wndclass.hbrBackground = (HBRUSH)GetStockObject(DKGRAY_BRUSH);
	wndclass.lpszMenuName = NULL;
	wndclass.lpszClassName = szAppName;
	if (RegisterClass(&wndclass)) {
        window_handle = CreateWindow(szAppName, szAppName, WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, NULL, NULL, hInstance, NULL);
        ShowWindow(window_handle, nShowCmd);
        UpdateWindow(window_handle);
        if (window_handle) {
            running = true;
            while (running) {
                while (PeekMessage(&message, NULL, 0, 0, PM_REMOVE)) {
                    if (message.message == WM_QUIT) {
                        running = false;
                    }
                    TranslateMessage(&message);
                    DispatchMessage(&message);
                }
                for (int controller_index = 0; controller_index < 4/*MAX_USER_COUNT*/; ++controller_index) {
                    XINPUT_STATE controller_state = {0};
                    if (XInputGetState(controller_index, &controller_state) == ERROR_SUCCESS) {
                        XINPUT_GAMEPAD *pad = &controller_state.Gamepad;
                        bool pad_up = pad->wButtons & XINPUT_GAMEPAD_DPAD_UP;
                        bool pad_down = pad->wButtons & XINPUT_GAMEPAD_DPAD_DOWN;
                        bool pad_left = pad->wButtons & XINPUT_GAMEPAD_DPAD_LEFT;
                        bool pad_right = pad->wButtons & XINPUT_GAMEPAD_DPAD_RIGHT;
                        bool pad_start = pad->wButtons & XINPUT_GAMEPAD_START;
                        bool pad_back = pad->wButtons & XINPUT_GAMEPAD_BACK;
                        bool pad_l_thumb = pad->wButtons & XINPUT_GAMEPAD_LEFT_THUMB;
                        bool pad_r_thumb = pad->wButtons & XINPUT_GAMEPAD_RIGHT_THUMB;
                        bool pad_l_shoulder = pad->wButtons & XINPUT_GAMEPAD_LEFT_SHOULDER;
                        bool pad_r_shoulder = pad->wButtons & XINPUT_GAMEPAD_RIGHT_SHOULDER;
                        bool pad_a = pad->wButtons & XINPUT_GAMEPAD_A;
                        bool pad_b = pad->wButtons & XINPUT_GAMEPAD_B;
                        bool pad_x = pad->wButtons & XINPUT_GAMEPAD_X;
                        bool pad_y = pad->wButtons & XINPUT_GAMEPAD_Y;
                        i16 stick_l_x = pad->sThumbLX;
                        i16 stick_l_y = pad->sThumbLY;
                        i16 stick_r_x = pad->sThumbRX;
                        i16 stick_r_y = pad->sThumbRY;
                    } else {
                        // controller unavailable
                    }
                }
                // game stuff
            }
        } else {
            MessageBox(NULL, TEXT("Window Creation Failure."), szAppName, MB_ICONERROR);
            return 0;
        }
	} else {
		MessageBox(NULL, TEXT("Class Registration Failure."), szAppName, MB_ICONERROR);
		return 0;
    }
	return message.wParam;
}

LRESULT CALLBACK Win32Proc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
	static int cxChar;
	static int cxCaps;
	static int cyChar;
	HDC hdc;
	PAINTSTRUCT ps;
	RECT rect;
	LPCWSTR strr = TEXT("njin::initalized");
	TEXTMETRIC tm;
	switch (message) {
        case WM_CREATE:
            hdc = GetDC(hwnd);
            GetTextMetrics(hdc, &tm);
            cxChar = tm.tmAveCharWidth;
            cxCaps = (tm.tmPitchAndFamily & 1 ? 3 : 2) * cxChar / 2;
            cyChar = tm.tmHeight + tm.tmExternalLeading;
            ReleaseDC(hwnd, hdc);
            return 0;
        // case WM_DEADCHAR:
        // case WM_SYSCHAR:
        case WM_SYSKEYDOWN:
        case WM_SYSKEYUP:
        case WM_CHAR:
        case WM_KEYDOWN:
        case WM_KEYUP: {
            u32 vkcode = wParam;
            bool was_down = ((lParam & (1 << 30)) != 0);
            bool is_down = ((lParam & (1 << 31)) == 0);
            if (was_down != is_down) {
                if (vkcode == 'W') {
                    printf("w: ");
                    if (is_down) {
                        printf("is down");
                    }
                    if (was_down) {
                        printf("was down");
                    }
                    printf("\n");
                } else if (vkcode == 'A') {
                    printf("a\n");
                } else if (vkcode == 'S') {
                    printf("s\n");
                } else if (vkcode == 'D') {
                    printf("d\n");
                } else if (vkcode == VK_SPACE) {
                    printf("space\n");
                } else if (vkcode == VK_ESCAPE) {
                    printf("shut down\n");
                    running = false;
                    return 0;
                } else if (vkcode == VK_UP) {
                    printf("up\n");
                } else if (vkcode == VK_DOWN) {
                    printf("down\n");
                } else if (vkcode == VK_LEFT) {
                    printf("left\n");
                } else if (vkcode == VK_RIGHT) {
                    printf("right\n");
                }
            }
        }
        return 0;
        case WM_PAINT:
            hdc = BeginPaint(hwnd, &ps);
            GetClientRect(hwnd, &rect);
            // DrawText(hdc, szAppName, -1, &rect, DT_SINGLELINE | DT_CENTER | DT_VCENTER);
            // TextOut(hdc, 0, cyChar * 1, strr, lstrlen(strr));
            EndPaint(hwnd, &ps);
            return 0;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        default:
            break;
	}
	return DefWindowProc(hwnd, message, wParam, lParam);
}
