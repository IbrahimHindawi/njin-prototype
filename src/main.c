#define UNICODE
#define WIN32_LEAN_AND_MEAN

#include <windows.h>
// #include <gl/gl.h>
#include <glad/wgl.h>
#include <glad/gl.h>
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
typedef HGLRC WINAPI wglCreateContextAttribsARB_type(HDC hdc, HGLRC hShareContext, const int *attribList);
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

//global
global TCHAR window_title[] = TEXT("njin");
global bool running = false;
global f32 vertices[] = {
    -.5f, -.5f, .0f, 
     .5f, -.5f, .0f,
     .0f,  .5f, .0f
};
global const char *vertexShaderSource = "#version 330 core\n"
    "layout (location = 0) in vec3 aPos;\n"
    "void main()\n"
    "{\n"
    "   gl_Position = vec4(aPos.x, aPos.y, aPos.z, 1.0);\n"
    "}\0";
global const char *fragmentShaderSource = "#version 330 core\n"
    "out vec4 FragColor;\n"
    "void main()\n"
    "{\n"
    "    FragColor = vec4(1.0f, 1.0f, 0.0f, 1.0f);\n"
    "}\0";
global u32 vao;
global u32 shaderProgram;

internal void setup() {
    u32 vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);

    u32 fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);

    // u32 shaderProgram = glCreateProgram();
    shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);  

    u32 vbo;
    // u32 vao;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);

    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0); 
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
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
            // DrawText(hdc, window_title, -1, &rect, DT_SINGLELINE | DT_CENTER | DT_VCENTER);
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
	wndclass.lpszClassName = window_title;

    RECT rect = {0};
    rect.right = 1024;
    rect.bottom = 576;
    DWORD window_style = WS_OVERLAPPEDWINDOW;
    AdjustWindowRect(&rect, window_style, false);

    // u32 vbo;
    // glGenBuffers(1, &vbo);
	if (RegisterClass(&wndclass)) {
        window_handle = CreateWindow(window_title, window_title, window_style, CW_USEDEFAULT, CW_USEDEFAULT, rect.right - rect.left, rect.bottom - rect.top, NULL, NULL, hInstance, NULL);
        HDC hdc = GetDC(window_handle);
        // init_opengl(window_handle);
        // Get a device context so I can set the pixel format later:
        if (hdc == NULL) {
            DestroyWindow(window_handle);
            MessageBox(NULL, TEXT("Failed to get Window's device context!"), window_title, MB_ICONERROR);
            return -1;
        }
        // Set the pixel format for the device context:
        PIXELFORMATDESCRIPTOR pfd = { };
        pfd.nSize = sizeof(pfd);
        pfd.nSize = sizeof(PIXELFORMATDESCRIPTOR);  // Set the size of the PFD to the size of the class
        pfd.dwFlags = PFD_DOUBLEBUFFER | PFD_SUPPORT_OPENGL | PFD_DRAW_TO_WINDOW;   // Enable double buffering, opengl support and drawing to a window
        pfd.iPixelType = PFD_TYPE_RGBA; // Set our application to use RGBA pixels
        pfd.cColorBits = 32;        // Give us 32 bits of color information (the higher, the more colors)
        pfd.cDepthBits = 32;        // Give us 32 bits of depth information (the higher, the more depth levels)
        pfd.iLayerType = PFD_MAIN_PLANE;    // Set the layer of the PFD
        int format = ChoosePixelFormat(hdc, &pfd);
        if (format == 0 || SetPixelFormat(hdc, format, &pfd) == FALSE) {
            ReleaseDC(window_handle, hdc);
            DestroyWindow(window_handle);
            MessageBox(NULL, TEXT("Failed to set a compatible pixel format!"), window_title, MB_ICONERROR);
            return -1;
        }
        // Create and enable a temporary (helper) opengl context:
        HGLRC temp_context = NULL;
        if (NULL == (temp_context = wglCreateContext(hdc))) {
            ReleaseDC(window_handle, hdc);
            DestroyWindow(window_handle);
            MessageBox(NULL, TEXT("Failed to create the initial rendering context!"), window_title, MB_ICONERROR);
            return -1;
        }
        wglMakeCurrent(hdc, temp_context);

        // Load WGL Extensions:
        gladLoaderLoadWGL(hdc);
        wglCreateContextAttribsARB = (wglCreateContextAttribsARB_type*)wglGetProcAddress("wglCreateContextAttribsARB");

        // Set the desired OpenGL version:
        int attributes[] = {
            WGL_CONTEXT_MAJOR_VERSION_ARB, 3,   // Set the MAJOR version of OpenGL to 3
            WGL_CONTEXT_MINOR_VERSION_ARB, 3,   // Set the MINOR version of OpenGL to 3
            // WGL_CONTEXT_FLAGS_ARB,
            // WGL_CONTEXT_FORWARD_COMPATIBLE_BIT_ARB, // Set our OpenGL context to be forward compatible
            0
        };

        // Create the final opengl context and get rid of the temporary one:
        HGLRC opengl_context = NULL;
        if (NULL == (opengl_context = wglCreateContextAttribsARB(hdc, NULL, attributes))) {
            wglDeleteContext(temp_context);
            ReleaseDC(window_handle, hdc);
            DestroyWindow(window_handle);
            MessageBox(NULL, TEXT("Failed to create the final rendering context!"), window_title, MB_ICONERROR);
            return -1;
        }
        wglMakeCurrent(NULL, NULL); // Remove the temporary context from being active
        wglDeleteContext(temp_context); // Delete the temporary OpenGL context
        wglMakeCurrent(hdc, opengl_context);    // Make our OpenGL 3.2 context current

        // Glad Loader!
        if (!gladLoaderLoadGL()) {
            wglMakeCurrent(NULL, NULL);
            wglDeleteContext(opengl_context);
            ReleaseDC(window_handle, hdc);
            DestroyWindow(window_handle);
            MessageBox(NULL, TEXT("Glad Loader failed!"), window_title, MB_ICONERROR);
            return -1;
        }

        ShowWindow(window_handle, nShowCmd);
        UpdateWindow(window_handle);

        setup();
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
                //input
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
                //update
                //render
                glClearColor(0.2f, 0.2f, 0.2f, 1.0f);
                glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

                // render start
                glUseProgram(shaderProgram);
                glBindVertexArray(vao);
                glDrawArrays(GL_TRIANGLES, 0, 3);
                // render end

                SwapBuffers(hdc);
            }
        } else {
            MessageBox(NULL, TEXT("Window Creation Failure."), window_title, MB_ICONERROR);
            return 0;
        }
	} else {
		MessageBox(NULL, TEXT("Class Registration Failure."), window_title, MB_ICONERROR);
		return 0;
    }
	return message.wParam;
}
