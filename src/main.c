#define UNICODE
#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <gl/gl.h>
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

internal void fatal_error(char *msg) {
    MessageBoxA(NULL, msg, "Error", MB_OK | MB_ICONEXCLAMATION);
    exit(EXIT_FAILURE);
}

//XINPUT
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

//GL
typedef HGLRC WINAPI wglCreateContextAttribsARB_type(HDC hdc, HGLRC hShareContext,
        const int *attribList);
wglCreateContextAttribsARB_type *wglCreateContextAttribsARB;

// See https://www.khronos.org/registry/OpenGL/extensions/ARB/WGL_ARB_create_context.txt for all values
#define WGL_CONTEXT_MAJOR_VERSION_ARB             0x2091
#define WGL_CONTEXT_MINOR_VERSION_ARB             0x2092
#define WGL_CONTEXT_PROFILE_MASK_ARB              0x9126

#define WGL_CONTEXT_CORE_PROFILE_BIT_ARB          0x00000001

typedef BOOL WINAPI wglChoosePixelFormatARB_type(HDC hdc, const int *piAttribIList,
        const FLOAT *pfAttribFList, UINT nMaxFormats, int *piFormats, UINT *nNumFormats);
wglChoosePixelFormatARB_type *wglChoosePixelFormatARB;

// See https://www.khronos.org/registry/OpenGL/extensions/ARB/WGL_ARB_pixel_format.txt for all values
#define WGL_DRAW_TO_WINDOW_ARB                    0x2001
#define WGL_ACCELERATION_ARB                      0x2003
#define WGL_SUPPORT_OPENGL_ARB                    0x2010
#define WGL_DOUBLE_BUFFER_ARB                     0x2011
#define WGL_PIXEL_TYPE_ARB                        0x2013
#define WGL_COLOR_BITS_ARB                        0x2014
#define WGL_DEPTH_BITS_ARB                        0x2022
#define WGL_STENCIL_BITS_ARB                      0x2023

#define WGL_FULL_ACCELERATION_ARB                 0x2027
#define WGL_TYPE_RGBA_ARB                         0x202B

internal void init_opengl_extensions(void) {
    // Before we can load extensions, we need a dummy OpenGL context, created using a dummy window.
    // We use a dummy window because you can only set the pixel format for a window once. For the
    // real window, we want to use wglChoosePixelFormatARB (so we can potentially specify options
    // that aren't available in PIXELFORMATDESCRIPTOR), but we can't load and use that before we
    // have a context.
    WNDCLASSA window_class = {
        .style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC,
        .lpfnWndProc = DefWindowProcA,
        .hInstance = GetModuleHandle(0),
        .lpszClassName = "Dummy_WGL_djuasiodwa",
    };

    if (!RegisterClassA(&window_class)) {
        fatal_error("Failed to register dummy OpenGL window.");
    }

    HWND dummy_window = CreateWindowExA(
        0,
        window_class.lpszClassName,
        "Dummy OpenGL Window",
        0,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        0,
        0,
        window_class.hInstance,
        0);

    if (!dummy_window) {
        fatal_error("Failed to create dummy OpenGL window.");
    }

    HDC dummy_dc = GetDC(dummy_window);

    PIXELFORMATDESCRIPTOR pfd = {
        .nSize = sizeof(pfd),
        .nVersion = 1,
        .iPixelType = PFD_TYPE_RGBA,
        .dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER,
        .cColorBits = 32,
        .cAlphaBits = 8,
        .iLayerType = PFD_MAIN_PLANE,
        .cDepthBits = 24,
        .cStencilBits = 8,
    };

    int pixel_format = ChoosePixelFormat(dummy_dc, &pfd);
    if (!pixel_format) {
        fatal_error("Failed to find a suitable pixel format.");
    }
    if (!SetPixelFormat(dummy_dc, pixel_format, &pfd)) {
        fatal_error("Failed to set the pixel format.");
    }

    HGLRC dummy_context = wglCreateContext(dummy_dc);
    if (!dummy_context) {
        fatal_error("Failed to create a dummy OpenGL rendering context.");
    }

    if (!wglMakeCurrent(dummy_dc, dummy_context)) {
        fatal_error("Failed to activate dummy OpenGL rendering context.");
    }

    wglCreateContextAttribsARB = (wglCreateContextAttribsARB_type*)wglGetProcAddress(
        "wglCreateContextAttribsARB");
    wglChoosePixelFormatARB = (wglChoosePixelFormatARB_type*)wglGetProcAddress(
        "wglChoosePixelFormatARB");

    wglMakeCurrent(dummy_dc, 0);
    wglDeleteContext(dummy_context);
    ReleaseDC(dummy_window, dummy_dc);
    DestroyWindow(dummy_window);
}

internal HGLRC init_opengl(HDC real_dc) {
    init_opengl_extensions();

    // Now we can choose a pixel format the modern way, using wglChoosePixelFormatARB.
    int pixel_format_attribs[] = {
        WGL_DRAW_TO_WINDOW_ARB,     GL_TRUE,
        WGL_SUPPORT_OPENGL_ARB,     GL_TRUE,
        WGL_DOUBLE_BUFFER_ARB,      GL_TRUE,
        WGL_ACCELERATION_ARB,       WGL_FULL_ACCELERATION_ARB,
        WGL_PIXEL_TYPE_ARB,         WGL_TYPE_RGBA_ARB,
        WGL_COLOR_BITS_ARB,         32,
        WGL_DEPTH_BITS_ARB,         24,
        WGL_STENCIL_BITS_ARB,       8,
        0
    };

    int pixel_format;
    UINT num_formats;
    wglChoosePixelFormatARB(real_dc, pixel_format_attribs, 0, 1, &pixel_format, &num_formats);
    if (!num_formats) {
        fatal_error("Failed to set the OpenGL 3.3 pixel format.");
    }

    PIXELFORMATDESCRIPTOR pfd;
    DescribePixelFormat(real_dc, pixel_format, sizeof(pfd), &pfd);
    if (!SetPixelFormat(real_dc, pixel_format, &pfd)) {
        fatal_error("Failed to set the OpenGL 3.3 pixel format.");
    }

    // Specify that we want to create an OpenGL 3.3 core profile context
    int gl33_attribs[] = {
        WGL_CONTEXT_MAJOR_VERSION_ARB, 3,
        WGL_CONTEXT_MINOR_VERSION_ARB, 3,
        WGL_CONTEXT_PROFILE_MASK_ARB,  WGL_CONTEXT_CORE_PROFILE_BIT_ARB,
        0,
    };

    HGLRC gl33_context = wglCreateContextAttribsARB(real_dc, 0, gl33_attribs);
    if (!gl33_context) {
        fatal_error("Failed to create OpenGL 3.3 context.");
    }

    if (!wglMakeCurrent(real_dc, gl33_context)) {
        fatal_error("Failed to activate OpenGL 3.3 rendering context.");
    }

    return gl33_context;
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

    RECT rect = {0};
    rect.right = 1024;
    rect.bottom = 576;
    DWORD window_style = WS_OVERLAPPEDWINDOW;
    AdjustWindowRect(&rect, window_style, false);

	if (RegisterClass(&wndclass)) {
        window_handle = CreateWindow(szAppName, szAppName, window_style, CW_USEDEFAULT, CW_USEDEFAULT, rect.right - rect.left, rect.bottom - rect.top, NULL, NULL, hInstance, NULL);
        HDC gldc = GetDC(window_handle);
        HGLRC glrc = init_opengl(gldc);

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
                glClearColor(1.0f, 0.5f, 0.5f, 1.0f);
                glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

                // Do OpenGL rendering here

                SwapBuffers(gldc);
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
