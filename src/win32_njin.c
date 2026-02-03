#define WIN32_LEAN_AND_MEAN
#define _CONSOLE

#include <windows.h>
#include <timeapi.h>
#include <glad/glad.h>
#include <xinput.h>
#include <tchar.h>

//---------------------------------------------------------------------------------------------------
// haikal metaprogramming monomorphization
//---------------------------------------------------------------------------------------------------
// primitives
//---------------------------------------------------------------------------------------------------
// haikal@Array:f32:p
// haikal@Array:u64:p
// haikal@Array:u32:p
// haikal@Array:u16:p
// haikal@Array:u8:p
// haikal@Array:i64:p
// haikal@Array:i32:p
// haikal@Array:i16:p
// haikal@Array:i8:p
// haikal@Array:bool:p
// haikal@Map:u32:p
// haikal@Map:i32:p
//---------------------------------------------------------------------------------------------------
// enums
//---------------------------------------------------------------------------------------------------
// haikal@Array:gops_state:e
// haikal@Array:gops_action:e
//---------------------------------------------------------------------------------------------------
// unions
//---------------------------------------------------------------------------------------------------
// haikal@Array:versors:u
// haikal@Array:mat4s:u
// haikal@Array:vec3s:u
// haikal@Array:vec4s:u
// haikal@Array:vec2s:u
//---------------------------------------------------------------------------------------------------
// structs
//---------------------------------------------------------------------------------------------------
// haikal@Array:AssimpNodeData:s
// haikal@Array:sops_key_position:s
// haikal@Array:sops_key_rotation:s
// haikal@Array:sops_key_scale:s
// haikal@Array:sops_bone:s
// haikal@Map:sops_bone_info:s
// haikal@Array:sops_animator:s
// @Array:Mesh:s
// haikal@Array:sops_texture:s
// haikal@Array:sops_vertex:s
// haikal@Array:sops_vertex_skin:s
// haikal@Array:sops_mesh_skin:s
// haikal@Array:sops_model_skin:s
// haikal@Array:shops_shader:s
// haikal@Array:gops_action_component_payload:s
// haikal@Array:gops_action_component_fragment:s
// haikal@Map:Array_i32:s

// compilation vars
#define FPS 60
// #define VSYNC
// #define LOG
// #define LOGTIMING
// #define COOK
// #define DEBUGRENDER

#define SAHA_IMPLEMENTATION
#include <saha.h>

#include "njin.h"
#include "win32_njin.h"

// haikal@Array:string8:s
#include "string8.h"
// haikal@Array:string8slice:s
#include "string8slice.h"

#include <Array.h>
#include <Map.h>

#include "string8_containers.h"
#include "string8slice_containers.h"

#include <core.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

typedef struct njin_window njin_window;
struct njin_window {
    // i32 width;
    // i32 height;
    RECT rect;
};
static_global njin_window render_window;
// static_global HWND window_handle;
static_global HWND window_handle;
static_global njin_log *gamelog;
#define WIDTH 1280
#define HEIGHT 720

static HCURSOR g_cursor_arrow;

char fops_buffer[fops_buffer_size];

//---------------------------------------------------------------------------------------------------
// global
//---------------------------------------------------------------------------------------------------
static_global TCHAR window_title[] = TEXT("njin");
static_global njin_window njinwindow = {0};
static_global u64 global_performance_counter_frequency;
static_global u64 time_previous_frame;
static_global bool running = false;
static_global bool paused = false;
static_global bool window_is_active = true;
static_global bool window_was_active = true;
static_global bool window_gpu_ready = false;

static_internal void fatal_error(char *msg) {
    MessageBoxA(NULL, msg, "Error", MB_OK | MB_ICONEXCLAMATION);
    exit(EXIT_FAILURE);
}

static_global njin_framebuffer game_framebuffer_payload;

//FILEOPS
//---------------------------------------------------------------------------------------------------
void platformReadFile(const char *file_path) {
    FILE *file_input;
    // file_input = fopen(file_path, "r");
    file_input = fopen(file_path, "r");
    if (!file_input) {
        DebugBreak();
    }
    assert(file_input);
    fseek(file_input, 0L, SEEK_END);
    u64 filesize = ftell(file_input);
    fseek(file_input, 0L, SEEK_SET);
    // printf("filesize = %lld\n", filesize);
    assert(filesize <= fops_buffer_size);
    if (file_input != NULL) {
        size_t newlen = fread(fops_buffer, sizeof(char), fops_buffer_size, file_input);
        if (ferror(file_input) != 0) {
            fputs("error reading file!", stderr);
        } else {
            fops_buffer[newlen++] = '\0';
        }
    }
    fclose(file_input);
}

static_internal u32 DEBUGWin32SafeTruncate(u64 value) {
    u32 result = 0;
    assert(result <= 0xFFFFFFFF);
    result = (u32)value;
    return result;
}

static_internal void DEBUGWin32FreeFileMemory(void *memory) {
    if (memory) {
        VirtualFree(memory, 0, MEM_RELEASE);
    }
}

structdef(DEBUGReadFileResult) {
    u32 ContentSize;
    void *ContentMemory;
};

static_internal DEBUGReadFileResult DEBUGWin32ReadEntireFile(LPCWSTR file_name) {
    DEBUGReadFileResult result = {0};
    HANDLE file_handle = CreateFile(file_name, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);
    if (file_handle != INVALID_HANDLE_VALUE) {
        LARGE_INTEGER file_size = {0};
        if (GetFileSizeEx(file_handle, &file_size)) {
            u32 file_size_32 = DEBUGWin32SafeTruncate(file_size.QuadPart);
            result.ContentMemory = VirtualAlloc(0, file_size_32, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
            if (result.ContentMemory) {
                DWORD bytes_read = 0;
                if (ReadFile(file_handle, result.ContentMemory, file_size_32, &bytes_read, 0) && (file_size_32 == bytes_read)) {
                    result.ContentSize = file_size_32;
                } else {
                    DEBUGWin32FreeFileMemory(result.ContentMemory);
                    result.ContentMemory = 0;
                    result.ContentSize = 0;
                }
            } else {
            }
        } else {
            CloseHandle(file_handle);
        }
    } else {
        printf("file not found!\n");
    }
    return result;
}

static_internal bool DEBUGWin32WriteFile(LPCWSTR file_name, u32 memory_size, void *memory) {
    bool result = false;
    HANDLE file_handle = CreateFile(file_name, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0);
    if (file_handle != INVALID_HANDLE_VALUE) {
        DWORD bytes_written;
        if (WriteFile(file_handle, memory, memory_size, &bytes_written, 0)) {
            result = bytes_written == memory_size;
        } else {
        }
        CloseHandle(file_handle);
    } else {
        //
    }
    return result;
}

//XINPUT
//---------------------------------------------------------------------------------------------------
#define X_INPUT_GET_STATE(name) DWORD WINAPI name(DWORD dwUserIndex, XINPUT_STATE* pState)
typedef X_INPUT_GET_STATE(x_input_get_state);
X_INPUT_GET_STATE(XInputGetStateStub) { return 0; }
static_global x_input_get_state *XInputGetState_ = XInputGetStateStub;
#define XInputGetState XInputGetState_

#define X_INPUT_SET_STATE(name) DWORD WINAPI name(DWORD dwUserIndex, XINPUT_VIBRATION* pVibration)
typedef X_INPUT_SET_STATE(x_input_set_state);
X_INPUT_SET_STATE(XInputSetStateStub) { return 0; }
static_global x_input_set_state *XInputSetState_ = XInputSetStateStub;
#define XInputSetState XInputSetState_

static_internal void loadXInput(void) {
    HMODULE XInputLibrary = LoadLibrary(TEXT("xinput1_4.dll"));
    if (XInputLibrary) {
        XInputGetState = (x_input_get_state *)GetProcAddress(XInputLibrary, "XInputGetState");
        XInputSetState = (x_input_set_state *)GetProcAddress(XInputLibrary, "XInputSetState");
    }
}

//---------------------------------------------------------------------------------------------------
// GL
//---------------------------------------------------------------------------------------------------
#define WGL_CONTEXT_MAJOR_VERSION_ARB 0x2091
#define WGL_CONTEXT_MINOR_VERSION_ARB 0X2092
#define WGL_CONTEXT_DEBUG_BIT_ARB 0x0001
#define WGL_CONTEXT_FLAGS_ARB 0X2094
#define WGL_CONTEXT_COREPROFILE_BIT_ARB 0x00000001
#define WGL_CONTEXT_PROFILE_MASK_ARB 0x9126
typedef HGLRC(WINAPI* PFNWGLCREATECONTEXTATTRIBSARBPROC) (HDC hDC, HGLRC hShareContext, const int* attribList);

typedef const char* (WINAPI* PFNWGLGETEXTENSIONSSTRINGEXTPROC)(void);
typedef BOOL (WINAPI* PFNWGLSWAPINTERVALEXTPROC)(int);
typedef int (WINAPI* PFNWGLGETSWAPINTERVALEXTPROC) (void);

#define error_string_create(error_string, error_string_buffer) { \
    const char* error_string = stringify(error_string); \
    u64 error_string_len = strlen(stringify(error_string)); \
    memcpy((error_string_buffer), stringify(error_string), error_string_len); \
}

//---------------------------------------------------------------------------------------------------
// GL DBG
//---------------------------------------------------------------------------------------------------
GLenum ropsCheckError(const char *file, int line) {
    GLenum errorCode;
    while ((errorCode = glGetError()) != GL_NO_ERROR) {
        char error_buffer[128] = {0};
        switch (errorCode) {
            case GL_INVALID_ENUM: error_string_create(ROPS_GL_INVALID_ENUM, error_buffer); break;
            case GL_INVALID_VALUE: error_string_create(ROPS_GL_INVALID_VALUE, error_buffer); break;
            case GL_INVALID_OPERATION: error_string_create(ROPS_GL_INVALID_OPERATION, error_buffer); break;
            case GL_STACK_OVERFLOW: error_string_create(ROPS_GL_STACK_OVERFLOW, error_buffer); break;
            case GL_STACK_UNDERFLOW: error_string_create(ROPS_GL_STACK_UNDERFLOW, error_buffer); break;
            case GL_OUT_OF_MEMORY: error_string_create(ROPS_GL_OUT_OF_MEMORY, error_buffer); break;
            case GL_INVALID_FRAMEBUFFER_OPERATION: error_string_create(ROPS_GL_INVALID_FRAMEBUFFER_OPERATION, error_buffer); break;
        }
        printf("RopsError: %s File: %s Line: %d\n", error_buffer, file, line);
    }
    return errorCode;
}


void GLAPIENTRY glDebugOutput(GLenum source, GLenum type, unsigned int id, GLenum severity, GLsizei length, const char *message, const void *userParam) {
    // ignore non-significant error/warning codes
    if(id == 131169 || id == 131185 || id == 131218 || id == 131204) return; 

    printf("---------------\n");
    printf("Debug message (%d):  %s \n", id, message);
    char error_buffer[256] = {0};

    switch (source)
    {
        case GL_DEBUG_SOURCE_API:             error_string_create(Source_API, error_buffer); printf("%s\n", error_buffer); break;
        case GL_DEBUG_SOURCE_WINDOW_SYSTEM:   error_string_create(Source_Window_System, error_buffer); printf("%s\n", error_buffer); break;
        case GL_DEBUG_SOURCE_SHADER_COMPILER: error_string_create(Source_Shader_Compiler, error_buffer); printf("%s\n", error_buffer); break;
        case GL_DEBUG_SOURCE_THIRD_PARTY:     error_string_create(Source_Third_Party, error_buffer); printf("%s\n", error_buffer); break;
        case GL_DEBUG_SOURCE_APPLICATION:     error_string_create(Source_Application, error_buffer); printf("%s\n", error_buffer); break;
        case GL_DEBUG_SOURCE_OTHER:           error_string_create(Source_Other, error_buffer); printf("%s\n", error_buffer); break;
    } printf("\n");

    switch (type)
    {
        case GL_DEBUG_TYPE_ERROR:               error_string_create(Type_Error, error_buffer); printf("%s\n", error_buffer); break;
        case GL_DEBUG_TYPE_DEPRECATED_BEHAVIOR: error_string_create(Type_Deprecated_Behaviour, error_buffer); printf("%s\n", error_buffer); break;
        case GL_DEBUG_TYPE_UNDEFINED_BEHAVIOR:  error_string_create(Type_Undefined_Behaviour, error_buffer); printf("%s\n", error_buffer); break; 
        case GL_DEBUG_TYPE_PORTABILITY:         error_string_create(Type_Portability, error_buffer); printf("%s\n", error_buffer); break;
        case GL_DEBUG_TYPE_PERFORMANCE:         error_string_create(Type_Performance, error_buffer); printf("%s\n", error_buffer); break;
        case GL_DEBUG_TYPE_MARKER:              error_string_create(Type_Marker, error_buffer); printf("%s\n", error_buffer);break;
        case GL_DEBUG_TYPE_PUSH_GROUP:          error_string_create(Type_Push_Group, error_buffer); printf("%s\n", error_buffer);break;
        case GL_DEBUG_TYPE_POP_GROUP:           error_string_create(Type_Pop_Group, error_buffer); printf("%s\n", error_buffer);break;
        case GL_DEBUG_TYPE_OTHER:               error_string_create(Type_Other, error_buffer); printf("%s\n", error_buffer); break;
    } printf("\n");
    
    switch (severity)
    {
        case GL_DEBUG_SEVERITY_HIGH:         error_string_create(Severity_high, error_buffer); printf("%s\n", error_buffer); break;
        case GL_DEBUG_SEVERITY_MEDIUM:       error_string_create(Severity_medium, error_buffer); printf("%s\n", error_buffer); break;
        case GL_DEBUG_SEVERITY_LOW:          error_string_create(Severity_low, error_buffer); printf("%s\n", error_buffer); break;
        case GL_DEBUG_SEVERITY_NOTIFICATION: error_string_create(Severity_notification, error_buffer); printf("%s\n", error_buffer); break;
    } printf("\n");
    printf("\n");
}

#define ropsCheckError_() ropsCheckError(__FILE__, __LINE__)

static_internal int initOpenGL(HWND window_handle, HDC hdc) {
    PIXELFORMATDESCRIPTOR pfd;
    memset(&pfd, 0, sizeof(PIXELFORMATDESCRIPTOR));
    pfd.nSize = sizeof(PIXELFORMATDESCRIPTOR);
    pfd.nVersion = 1;
    pfd.dwFlags = PFD_SUPPORT_OPENGL | PFD_DRAW_TO_WINDOW | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 24;

    pfd.cDepthBits = 32;
    pfd.cStencilBits = 8;

    int pixelFormat = ChoosePixelFormat(hdc, &pfd);
    SetPixelFormat(hdc, pixelFormat, &pfd );

    HGLRC tempRC = wglCreateContext(hdc);
    wglMakeCurrent(hdc, tempRC);
    PFNWGLCREATECONTEXTATTRIBSARBPROC wglCreateContextAttribsARB = NULL;
    wglCreateContextAttribsARB = (PFNWGLCREATECONTEXTATTRIBSARBPROC)wglGetProcAddress("wglCreateContextAttribsARB");

    const int attribList[] = {
        WGL_CONTEXT_MAJOR_VERSION_ARB, 4,
        WGL_CONTEXT_MINOR_VERSION_ARB, 3,
#ifdef DEBUGRENDERCALLBACK
        WGL_CONTEXT_FLAGS_ARB, WGL_CONTEXT_DEBUG_BIT_ARB,
#endif
        WGL_CONTEXT_PROFILE_MASK_ARB,
        WGL_CONTEXT_COREPROFILE_BIT_ARB, 0
    };
    
    HGLRC hglrc = wglCreateContextAttribsARB(hdc, 0, attribList);
    wglMakeCurrent(NULL, NULL);
    wglDeleteContext(tempRC);
    wglMakeCurrent(hdc, hglrc);

    if (!gladLoadGL()) {
        printf("njin: OpenGL: Could not initialize GLAD \n");
        return  false;
    } else {
        printf("njin: OpenGL: Version: %d.%d\n", GLVersion.major, GLVersion.minor);
    }
    printf("njin: OpenGL: Vendor: %s\n", (const char*)glGetString(GL_VENDOR));
    printf("njin: OpenGL: Renderer: %s\n", (const char*)glGetString(GL_RENDERER));
    // printf("Version: %s\n", (const char*)glGetString(GL_VERSION));
    printf("njin: OpenGL: Shading Language: %s\n", (const char*)glGetString(GL_SHADING_LANGUAGE_VERSION));

    PFNWGLGETEXTENSIONSSTRINGEXTPROC _wglGetExtensionsStringEXT = (PFNWGLGETEXTENSIONSSTRINGEXTPROC)wglGetProcAddress("wglGetExtensionsStringEXT");
    bool swapControlSupported = strstr(_wglGetExtensionsStringEXT(), "WGL_EXT_swap_control") != 0;
#ifdef VSYNC
    bool vsyncenable = true;
#else
    bool vsyncenable = false;
#endif
    if (swapControlSupported) {
        PFNWGLSWAPINTERVALEXTPROC wglSwapIntervalEXT = (PFNWGLSWAPINTERVALEXTPROC)wglGetProcAddress("wglSwapIntervalEXT");
        PFNWGLGETSWAPINTERVALEXTPROC wglGetSwapIntervalEXT = (PFNWGLGETSWAPINTERVALEXTPROC)wglGetProcAddress("wglGetSwapIntervalEXT");
        // int i = wglGetSwapIntervalEXT();
        // printf("i = %d\n", i);
        if (vsyncenable) {
            if (wglSwapIntervalEXT(1)) {
                printf("njin: OpenGL: VSync enabled \n");
            } else {
                printf("njin: OpenGL: Could not enable VSync");
                return  false;
            }
        }
    } else {
        printf("njin: OpenGL: WGL_EXT_swap_control not supported \n");
    }

    int flags;
    glGetIntegerv(GL_CONTEXT_FLAGS, &flags);
    if (flags & GL_CONTEXT_FLAG_DEBUG_BIT) {
        printf("njin: OpenGL: Debug Mode Enabled!\n");
        glEnable(GL_DEBUG_OUTPUT);
        glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
        glDebugMessageCallback(glDebugOutput, NULL);
        glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DONT_CARE, 0, NULL, GL_TRUE);
    }
    // glDebugMessageInsert(GL_DEBUG_SOURCE_APPLICATION, GL_DEBUG_TYPE_ERROR, 1337, GL_DEBUG_SEVERITY_HIGH, -1, "RAX TEST CALLBACK ***** SHOULD PRINT *****");
    return true;
}

//WIN32
//---------------------------------------------------------------------------------------------------
inline f32 RoundReal32ToInt32(f32 Real32) {
    f32 Result = (f32)_mm_cvtss_si32(_mm_set_ss(Real32));
    return(Result);
}

inline LARGE_INTEGER Win32GetWallClock(void) {
    LARGE_INTEGER Result;
    QueryPerformanceCounter(&Result);
    return(Result);
}

inline f32 Win32GetSecondsElapsed(LARGE_INTEGER Start, LARGE_INTEGER End) {
    f32 Result = ((f32)(End.QuadPart - Start.QuadPart) / (f32)global_performance_counter_frequency);
    return(Result);
}

static_internal void win32_process_xinput_digital_button(DWORD XInputButtonState, njin_button_state *old_state, DWORD button_bit, njin_button_state *new_state) {
    new_state->ended_down = (XInputButtonState & button_bit) == button_bit;
    new_state->half_transition_count = (old_state->ended_down != new_state->ended_down) ? 1 : 0;
}

static_internal void win32_process_keyboard_message(njin_button_state *new_state, bool is_down) {
    if (new_state->ended_down != is_down) {
        new_state->ended_down = is_down;
        ++new_state->half_transition_count;
    }
}

static_internal void win32_input_reset(njin_input *input) {
    for (i32 controller_count = 0; controller_count < sizeofarray(input->Controllers); ++controller_count) {
        input->Controllers[controller_count].StickAverage = (vec3s){};
        for (i32 button_count = 0; button_count < sizeofarray(input->Controllers->Buttons); ++button_count) {
            input->Controllers[controller_count].Buttons[button_count] = (njin_button_state){};
        }
    }
    for (i32 mouse_button_count = 0; mouse_button_count < sizeofarray(input->MouseButtons); ++mouse_button_count) {
        input->MouseButtons[mouse_button_count] = (njin_button_state){};
    }
    // input->MousePos = (vec3s){};
}

static_internal f32 Win32ProcessXInputStickValue(SHORT value) {
    const i32 deadzone = 8689;
    f32 result = 0;
    if(value < -deadzone) {
        result = (f32)((value + deadzone) / (32768.0f - deadzone));
    }
    else if(value > deadzone) {
        result = (f32)((value - deadzone) / (32767.0f - deadzone));
    }
    return(result);
}

static_internal vec2s Win32ProcessXInputStickValueVector(SHORT x, SHORT y) {
    vec2s input = {x, y};
    vec2s result = {};
    f32 magnitude = glms_vec2_norm(input);
    f32 nx = x / magnitude;
    f32 ny = y / magnitude;
    f32 normalized_magnitude = 0;
    const i32 deadzone = 8689;
    if (magnitude > deadzone) {
        if (magnitude > 32767.f) {
            magnitude = 32767.f;
        }
        magnitude -= deadzone;
        result = (vec2s){x, y};
        normalized_magnitude = magnitude / (32767.f - deadzone);
    } else {
        magnitude = 0.f;
        normalized_magnitude = 0.f;
        result = (vec2s){0.f};
    }
    return(result);
}

static void win32_raw_mouse_set_nolegacy(HWND hwnd, bool nolegacy) {
    RAWINPUTDEVICE rid = {0};
    rid.usUsagePage = 0x01;
    rid.usUsage = 0x02; // mouse
    rid.dwFlags = nolegacy ? RIDEV_NOLEGACY : 0;
    rid.hwndTarget = hwnd;

    if (!RegisterRawInputDevices(&rid, 1, sizeof(rid))) {
        DebugBreak();
    }
}

static void win32_raw_mouse_disable_legacy(HWND hwnd) {
    RAWINPUTDEVICE rid = {0};
    rid.usUsagePage = 0x01;
    rid.usUsage = 0x02; // mouse
    rid.dwFlags = RIDEV_INPUTSINK | RIDEV_NOLEGACY;
    rid.hwndTarget = hwnd;

    if (!RegisterRawInputDevices(&rid, 1, sizeof(rid))) {
        DebugBreak();
    }
}

// static_internal void win32_process_pending_messages(njin_game_controller *KeyboardController) {
//     MSG message;
// 
//     while (PeekMessage(&message, 0, 0, 0, PM_REMOVE)) {
//         switch (message.message) {
// 
//             case WM_QUIT: {
//                 running = false;
//             } break;
// 
//             case WM_MOUSEMOVE: {
//                 // Keep only the most recent mouse move for this frame.
//                 MSG m;
//                 while (PeekMessage(&m, 0, WM_MOUSEMOVE, WM_MOUSEMOVE, PM_REMOVE)) {
//                     message = m;
//                 }
// 
//                 // Optionally extract coords from message instead of polling:
//                 // int x = GET_X_LPARAM(message.lParam);
//                 // int y = GET_Y_LPARAM(message.lParam);
//                 // new_input->MousePos = {x, y};
//             } break;
// 
//             case WM_SYSKEYDOWN:
//             case WM_SYSKEYUP:
//             case WM_KEYDOWN:
//            case WM_KEYUP: {
//                u32 vkcode = (u32)message.wParam;
//                bool was_down = ((message.lParam & (1 << 30)) != 0);
//                bool is_down = ((message.lParam & (1 << 31)) == 0);
//                if (was_down != is_down) {
//                    if (vkcode == VK_ESCAPE) {
//                        win32_process_keyboard_message(&KeyboardController->Start, is_down);
//                        running = false;
//                    } else if (vkcode == 'W') {
//                        win32_process_keyboard_message(&KeyboardController->Up, is_down);
//                        // printf("w: ");
//                        // if (is_down) {
//                        //     printf("is down");
//                        // }
//                        // if (was_down) {
//                        //     printf("was down");
//                        // }
//                        // printf("\n");
//                    } else if (vkcode == 'S') {
//                        win32_process_keyboard_message(&KeyboardController->Down, is_down);
//                        // printf("s\n");
//                    } else if (vkcode == 'A') {
//                        win32_process_keyboard_message(&KeyboardController->Left, is_down);
//                        // printf("a\n");
//                    } else if (vkcode == 'D') {
//                        win32_process_keyboard_message(&KeyboardController->Right, is_down);
//                        // printf("d\n");
//                    } else if (vkcode == VK_SPACE) {
//                        win32_process_keyboard_message(&KeyboardController->A, is_down);
//                        // printf("space\n");
//                    } else if (vkcode == VK_SHIFT) {
//                        win32_process_keyboard_message(&KeyboardController->B, is_down);
//                        // printf("s\n");
//                    } else if (vkcode == 'Q') {
//                        win32_process_keyboard_message(&KeyboardController->LeftShoulder, is_down);
//                        // printf("a\n");
//                    } else if (vkcode == '6') {
//                        win32_process_keyboard_message(&KeyboardController->Back, is_down);
//                        // printf("6\n");
//                    } else if (vkcode == 'E') {
//                        win32_process_keyboard_message(&KeyboardController->Y, is_down);
//                        // printf("s\n");
//                    } else if (vkcode == 'R') {
//                        win32_process_keyboard_message(&KeyboardController->RightShoulder, is_down);
//                        // printf("a\n");
//                    } else if (vkcode == VK_UP) {
//                        win32_process_keyboard_message(&KeyboardController->Up, is_down);
//                        // printf("up\n");
//                    } else if (vkcode == VK_DOWN) {
//                        win32_process_keyboard_message(&KeyboardController->Down, is_down);
//                        // printf("down\n");
//                    } else if (vkcode == VK_LEFT) {
//                        win32_process_keyboard_message(&KeyboardController->Left, is_down);
//                        // printf("left\n");
//                    } else if (vkcode == VK_RIGHT) {
//                        win32_process_keyboard_message(&KeyboardController->Right, is_down);
//                        // printf("right\n");
//                    } else if (vkcode == 'P') {
//                        // paused = paused == true ? false : true;
//                        if (!paused) {
//                            paused = true;
//                        }
//                        // if (!paused) { paused = true; }
//                    }
//                    bool altwasdown = (message.lParam & (1 << 29));
//                    if((vkcode == VK_F4) && altwasdown) {
//                        printf("njin: shut down\n");
//                        running = false;
//                    } else if (vkcode == 'P' && altwasdown) {
//                        if (paused) {
//                            paused = false;
//                        }
//                    }
//                }
//            } break;
//             default: {
//                 TranslateMessage(&message);
//                 DispatchMessageA(&message);
//             } break;
//         }
//     }
// }

void win32_set_borderless_fullscreen(HWND hwnd) {
    // HMONITOR monitor = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);

    // MONITORINFO mi = { sizeof(mi) };
    // GetMonitorInfo(monitor, &mi);

    // SetWindowLong(hwnd, GWL_STYLE, WS_POPUP | WS_VISIBLE);

    // SetWindowPos(hwnd, HWND_TOP,
    //     mi.rcMonitor.left,
    //     mi.rcMonitor.top,
    //     mi.rcMonitor.right  - mi.rcMonitor.left,
    //     mi.rcMonitor.bottom - mi.rcMonitor.top,
    //     SWP_FRAMECHANGED);
    HMONITOR monitor = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);

    MONITORINFO mi = {0};
    mi.cbSize = sizeof(mi);
    GetMonitorInfo(monitor, &mi);

    LONG style = GetWindowLong(hwnd, GWL_STYLE);
    style &= ~(WS_CAPTION | WS_THICKFRAME | WS_SYSMENU | WS_MINIMIZE | WS_MAXIMIZE);
    style |= WS_VISIBLE;
    SetWindowLong(hwnd, GWL_STYLE, style);

    LONG ex = GetWindowLong(hwnd, GWL_EXSTYLE);
    ex &= ~(WS_EX_DLGMODALFRAME | WS_EX_CLIENTEDGE | WS_EX_STATICEDGE);
    SetWindowLong(hwnd, GWL_EXSTYLE, ex);

    SetWindowPos(hwnd, 0,
        mi.rcMonitor.left,
        mi.rcMonitor.top,
        mi.rcMonitor.right - mi.rcMonitor.left,
        mi.rcMonitor.bottom - mi.rcMonitor.top,
        SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
}

static_internal void win32_process_pending_messages(njin_game_controller *KeyboardController) {
    MSG message;
    i32 msg_count = 0;
    // i32 processed = 0;
    // i32 const msg_max_count = 128;
    while(PeekMessage(&message, 0, 0, 0, PM_REMOVE)) {
    // while(processed < msg_max_count && PeekMessage(&message, 0, 0, 0, PM_REMOVE)) {
        // if (msg_count > 128) {
        //     // print some of them
        //     printf("msg=%u\n", (u32)message.message);
        // }
        ++msg_count;
        // ++processed;
        switch(message.message) {
            case WM_QUIT: {
                running = false;
            } break;
            case WM_MOUSEMOVE:
            case WM_NCMOUSEMOVE:
            case WM_MOUSEHOVER:
            case WM_NCMOUSEHOVER: {
                // ignore; we poll mouse position anyway
            } break;
            // case WM_MOUSE: // should we process mouse from here?
            case WM_SYSKEYDOWN:
            case WM_SYSKEYUP:
            case WM_KEYDOWN:
            case WM_KEYUP: {
                u32 vkcode = (u32)message.wParam;
                bool was_down = ((message.lParam & (1 << 30)) != 0);
                bool is_down = ((message.lParam & (1 << 31)) == 0);
                if (was_down != is_down) {
                    if (vkcode == VK_ESCAPE) {
                        win32_process_keyboard_message(&KeyboardController->Start, is_down);
                        // running = false;
                        // note(ibrahim): make it pausable
                        // if (!paused) { paused = true; } else { paused = false; }
                        // paused = paused == true ? false : true;
                    } else if (vkcode == 'W') {
                        win32_process_keyboard_message(&KeyboardController->Up, is_down);
                        // printf("w: ");
                        // if (is_down) {
                        //     printf("is down");
                        // }
                        // if (was_down) {
                        //     printf("was down");
                        // }
                        // printf("\n");
                    } else if (vkcode == 'S') {
                        win32_process_keyboard_message(&KeyboardController->Down, is_down);
                        // printf("s\n");
                    } else if (vkcode == 'A') {
                        win32_process_keyboard_message(&KeyboardController->Left, is_down);
                        // printf("a\n");
                    } else if (vkcode == 'D') {
                        win32_process_keyboard_message(&KeyboardController->Right, is_down);
                        // printf("d\n");
                    } else if (vkcode == VK_SPACE) {
                        win32_process_keyboard_message(&KeyboardController->A, is_down);
                        // printf("space\n");
                    } else if (vkcode == VK_SHIFT) {
                        win32_process_keyboard_message(&KeyboardController->B, is_down);
                        // printf("s\n");
                    } else if (vkcode == 'Q') {
                        win32_process_keyboard_message(&KeyboardController->LeftShoulder, is_down);
                        // printf("a\n");
                    } else if (vkcode == '6') {
                        win32_process_keyboard_message(&KeyboardController->Back, is_down);
                        // printf("6\n");
                    } else if (vkcode == 'E') {
                        win32_process_keyboard_message(&KeyboardController->Y, is_down);
                        // printf("s\n");
                    } else if (vkcode == 'R') {
                        win32_process_keyboard_message(&KeyboardController->RightShoulder, is_down);
                        // printf("a\n");
                    } else if (vkcode == VK_UP) {
                        win32_process_keyboard_message(&KeyboardController->Up, is_down);
                        // printf("up\n");
                    } else if (vkcode == VK_DOWN) {
                        win32_process_keyboard_message(&KeyboardController->Down, is_down);
                        // printf("down\n");
                    } else if (vkcode == VK_LEFT) {
                        win32_process_keyboard_message(&KeyboardController->Left, is_down);
                        // printf("left\n");
                    } else if (vkcode == VK_RIGHT) {
                        win32_process_keyboard_message(&KeyboardController->Right, is_down);
                        // printf("right\n");
                    } else if (vkcode == 'P') {
                        // paused = paused == true ? false : true;
                        // if (!paused) { paused = true; }
                    }
                    bool altwasdown = (message.lParam & (1 << 29));
                    if((vkcode == VK_F4) && altwasdown) {
                        printf("njin: shut down\n");
                        running = false;
                    } /* else if (vkcode == 'P' && altwasdown) {
                        if (paused) {
                            paused = false;
                        }
                    } */
                }
            } break;
            default: {
                TranslateMessage(&message);
                DispatchMessageA(&message);
            } break;
        }
    }
    MSG dummy;
    // Nuke remaining mouse move spam without per-message work
    while (PeekMessage(&dummy, 0, WM_MOUSEMOVE, WM_MOUSEMOVE, PM_REMOVE)) {}
    while (PeekMessage(&dummy, 0, WM_NCMOUSEMOVE, WM_NCMOUSEMOVE, PM_REMOVE)) {}
    // log(gamelog, "------------------------------");
    // log(gamelog, "njin: msg_count = %d          ",  msg_count);
    // log(gamelog, "------------------------------");
    // printf("------------------------------\n");
    // printf("njin: msg_count = %d          \n",  msg_count);
    // printf("------------------------------\n");
}

// BOOL WindowResize(HWND hWnd, WPARAM wParam, LPARAM lParam) {
//     int width = LOWORD(lParam);
//     // int height = HIWORD(lParam) - toolbar.rect.bottom;
//     int height = HIWORD(lParam);
// 
//     // Get the window and client dimensions
//     GetWindowRect(hWnd, &window.wind);
//     GetClientRect(hWnd, &window.rect);
// 
//     if (width < (height * WIDTH) / HEIGHT)
//     {
//         // Calculate desired window width and height
//         int border = (window.wind.right - window.wind.left) - window.rect.right;
//         int header = (window.wind.bottom - window.wind.top) - window.rect.bottom;
//         width = ((height * WIDTH) / HEIGHT) + border;
//         // height = height + toolbar.rect.bottom + header;
//         height = height + header;
// 
//         // Set new dimensions
//         SetWindowPos(hWnd, NULL, 0, 0, width, height, SWP_NOMOVE | SWP_NOZORDER);
//         return true;
//     }
// 
//     // EnumChildWindows(hWnd, EnumChildProc, lParam);
//     return true;
// }

LRESULT CALLBACK win32_prock(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
	// static int cxChar;
	// static int cxCaps;
	// static int cyChar;
	// TEXTMETRIC tm;
	HDC hdc;
	PAINTSTRUCT ps;
	switch (message) {
        case WM_ACTIVATEAPP: {
            // wParam -> is app activated?
            window_is_active = (wParam != 0);
            return 0;
        }
        case WM_KILLFOCUS: {
            window_is_active = false;
            return 0;
        }
        case WM_SETFOCUS: {
            window_is_active = true;
            return 0;
        }
        case WM_SIZE: {
            // printf("njin: Called Window Size\n");
            // printf("njin: Screen Width = %ld\n", render_window.rect.right);
            // printf("njin: Screen Height = %ld\n", render_window.rect.bottom);
            render_window.rect.right = LOWORD(lParam);
            render_window.rect.bottom = HIWORD(lParam);
#ifdef MRT
            destroySceneFBO(&game_framebuffer_payload.fbo, &game_framebuffer_payload.color_tex, &game_framebuffer_payload.normal_tex, &game_framebuffer_payload.depth_tex);
            createSceneFBO(&game_framebuffer_payload.fbo, &game_framebuffer_payload.color_tex, &game_framebuffer_payload.normal_tex, &game_framebuffer_payload.depth_tex, render_window.rect.right, render_window.rect.bottom);
#endif
            // note(ibrahim): fix this!
            if (window_gpu_ready) {
                glViewport(0, 0, render_window.rect.right, render_window.rect.bottom);
            }
            return 0;
        }
        // break;
        case WM_CREATE: {
            hdc = GetDC(hwnd);
            // GetTextMetrics(hdc, &tm);
            // cxChar = tm.tmAveCharWidth;
            // cxCaps = (tm.tmPitchAndFamily & 1 ? 3 : 2) * cxChar / 2;
            // cyChar = tm.tmHeight + tm.tmExternalLeading;
            ReleaseDC(hwnd, hdc);
            return 0;
        }
        // case WM_DEADCHAR:
        // case WM_SYSCHAR:
        // case WM_SYSKEYDOWN:
        // case WM_SYSKEYUP:
        // case WM_CHAR:
        // case WM_KEYDOWN:
        // case WM_KEYUP: {
        //     // printf("Keyboard input came in through a non-dispatch message!\n");
        // }
        case WM_PAINT: {
            hdc = BeginPaint(hwnd, &ps);
            // GetClientRect(hwnd, &rect);
            // // DrawText(hdc, window_title, -1, &rect, DT_SINGLELINE | DT_CENTER | DT_VCENTER);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_DESTROY: {
            PostQuitMessage(0);
            return 0;
        }
        // case WM_SETCURSOR: {
        //     if ((HWND)wParam == hwnd) {
        //         // mouse over window
        //         if (LOWORD(lParam) == HTCLIENT) {
        //             SetCursor(g_cursor_arrow);
        //             return TRUE;
        //         }
        //     }
        // }
        default: {
            break;
        }
	}
	return DefWindowProc(hwnd, message, wParam, lParam);
}

#define COUNT 8192
DWORD WINAPI proc(LPVOID parm) {
    int *num = (int *)parm;
    DWORD tid = GetCurrentThreadId();
    printf("tid[%lu]: job started: data = %d \n", tid, *num);
    int i = 0;
    while (i < COUNT) {
        i += 1;
        *num += 1;
    }
    printf("tid[%lu]: job ended: data = %d \n", tid, *num);
    return 0;
    return 0;
}

char *startstring = "njin: start\n";

// force discrete GPU
__declspec(dllexport) DWORD NvOptimusEnablement = 0x00000001;
__declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;

#ifdef _CONSOLE
int main(int argc, char* argv[]) {
#else
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR szCmdLine, int nShowCmd) {
#endif
    system("cls");
    HANDLE stdouthandle = GetStdHandle(STD_OUTPUT_HANDLE);
    WriteFile(stdouthandle, startstring, strlen(startstring), NULL, NULL);
    LARGE_INTEGER PerfCountFrequencyResult;
    QueryPerformanceFrequency(&PerfCountFrequencyResult);
    i64 PerfCountFrequency = PerfCountFrequencyResult.QuadPart;

    loadXInput();

	int cxScreen = GetSystemMetrics(SM_CXSCREEN);
	int cyScreen = GetSystemMetrics(SM_CYSCREEN);
    MSG message = {0};
#ifdef _CONSOLE
	HINSTANCE hInstance = GetModuleHandle(NULL);
	int nShowCmd = 10;
#endif
	WNDCLASS wndclass = {0};
	wndclass.style = CS_HREDRAW | CS_VREDRAW;
	wndclass.lpfnWndProc = win32_prock;
	wndclass.cbClsExtra = 0;
	wndclass.cbWndExtra = 0;
	wndclass.hInstance = hInstance;
	wndclass.hIcon = LoadIcon(NULL, IDI_APPLICATION);
	wndclass.hCursor = LoadCursor(NULL, IDC_ARROW);
	wndclass.hbrBackground = (HBRUSH)GetStockObject(DKGRAY_BRUSH);
	wndclass.lpszMenuName = NULL;
	wndclass.lpszClassName = window_title;
    // RECT rect = {0};
    render_window.rect.right = WIDTH;
    render_window.rect.bottom = HEIGHT;
    DWORD window_style = WS_OVERLAPPEDWINDOW;
    AdjustWindowRect(&render_window.rect, window_style, false);

    // DEBUGReadFileResult result = DEBUGWin32ReadEntireFile(TEXT("src/win32_njin.c"));
    // if (result.ContentMemory) {
    //     DEBUGWin32WriteFile(TEXT("C:/temp/test.txt"), result.ContentSize, result.ContentMemory);
    //     DEBUGWin32FreeFileMemory(result.ContentMemory);
    // }

    // NOTE(casey): Set the Windows scheduler granularity to 1ms
    // so that our Sleep() can be more granular.
    UINT DesiredSchedulerMS = 1;
    bool SleepIsGranular = (timeBeginPeriod(DesiredSchedulerMS) == TIMERR_NOERROR);
    // bool SleepIsGranular = true;

    i32 x = 0;
    printf("x = %d\n", x);
    HANDLE tid0 = CreateThread(NULL, 0, proc, &x, 0, NULL);
    if (!tid0) {
        printf("error creating tid0\n");
        return 1;
    }
    printf("created tid0\n");
    WaitForSingleObject(tid0, INFINITE);
    printf("x = %d\n", x);
    CloseHandle(tid0);

	printf("njin: initialized\n");
	if (RegisterClass(&wndclass)) {
        // window_handle = CreateWindow(window_title, window_title, window_style, CW_USEDEFAULT, CW_USEDEFAULT, rect.right - rect.left, rect.bottom - rect.top, NULL, NULL, hInstance, NULL);
        g_cursor_arrow = wndclass.hCursor;
        window_handle = CreateWindow(window_title, window_title, window_style, 400, 200, render_window.rect.right - render_window.rect.left, render_window.rect.bottom - render_window.rect.top, NULL, NULL, hInstance, NULL);
        win32_set_borderless_fullscreen(window_handle);
        // win32_raw_mouse_disable_legacy(window_handle);

        HDC hdc = GetDC(window_handle);
        window_gpu_ready = initOpenGL(window_handle, hdc);
        ShowWindow(window_handle, nShowCmd);
        UpdateWindow(window_handle);
        if (window_handle) {
            running = true;
            njin_input gameinput[2] = {0};
            njin_input *new_input = &gameinput[0];
            njin_input *old_input = &gameinput[1];
            njin_memory game_memory = {0};
            // game_memory.permanent = Megabytes(64);
            // game_memory.permanent = VirtualAlloc(0, game_memory.permanent, MEM_RESERVE|MEM_COMMIT, PAGE_READWRITE);
            // game_memory.TransientStorageSize = Gigabytes(4);
            // game_memory.transient = VirtualAlloc(0, game_memory.TransientStorageSize, MEM_RESERVE|MEM_COMMIT, PAGE_READWRITE);
            memops_arena_initialize(&game_memory.permanent);
            memops_arena_initialize(&game_memory.transient);
            memops_arena_initialize(&game_memory.world);
            // gamelog = memops_arena_push_struct(&game_memory.permanent, njin_log);
            gamelog = (njin_log *)malloc(sizeof(njin_log));
            ZeroMemory(gamelog, sizeof(njin_log));
            // *gamelog = {0};
            logInit(gamelog);

            // gameclocks.deltatime = gameclocks.fixedtimestep;
            // printf("njin: timing: fixedfps = %f\n", gameclocks.framespersecond);
            // printf("njin: timing: fixedtimestep = %fms\n", gameclocks.fixedtimestep);
            int refreshrate = GetDeviceCaps(hdc, VREFRESH);
            printf("njin: RefreshRate = %d\n", refreshrate);
            // printf("njin: sizeof(bool) = %llu\n", sizeof(bool));
#ifdef VSYNC
            njin_clocks gameclocks = {
                .framespersecond = refreshrate,
                .fixedtimestep = 1.f / cast(f32, refreshrate),
            };
#else
            njin_clocks gameclocks = {
                .framespersecond = FPS,
                .fixedtimestep = 1.f / cast(f32, FPS),
            };
#endif
            // if(refreshrate > 1) { gameclocks.framespersecond = refreshrate; }
            f32 GameUpdateHz = (f32)(gameclocks.framespersecond) / 2;
            i32 ExpectedFramesPerUpdate = 1;
            f32 TargetSecondsPerFrame = (f32)ExpectedFramesPerUpdate / (f32)GameUpdateHz;

            // LARGE_INTEGER LastCounter = Win32GetWallClock();
            // LARGE_INTEGER FlipWallClock = Win32GetWallClock();
            LARGE_INTEGER LastCounter;
            QueryPerformanceCounter(&LastCounter);

            i64 LastCycleCount = __rdtsc();
            time_previous_frame = GetTickCount64();
            ShowCursor(FALSE);
            // if (game_memory.permanent && game_memory.transient) {
            if (game_memory.transient.base && game_memory.permanent.base) {
                while (running) {
                    // game input
                    // keyboard
                    njin_game_controller *old_keyboard_controller = &old_input->Controllers[0];
                    njin_game_controller *new_keyboard_controller = &new_input->Controllers[0];
                    njin_game_controller zero_controller = {0};
                    *new_keyboard_controller = zero_controller;
                    new_keyboard_controller->IsConnected = true;
                    for (i32 button_index = 0; button_index < sizeofarray(new_keyboard_controller->Buttons); ++button_index) {
                        new_keyboard_controller->Buttons[button_index].ended_down = old_keyboard_controller->Buttons[button_index].ended_down;
                    }

                    win32_process_pending_messages(new_keyboard_controller);
                    // mouse
                    POINT mousepos;
                    GetCursorPos(&mousepos);
                    ScreenToClient(window_handle, &mousepos);
                    new_input->MousePos.x = mousepos.x;
                    new_input->MousePos.y = mousepos.y;
                    for (i32 b = 0; b < sizeofarray(new_input->MouseButtons); ++b) {
                        new_input->MouseButtons[b].half_transition_count = 0;
                        new_input->MouseButtons[b].ended_down = old_input->MouseButtons[b].ended_down;
                    }
                    win32_process_keyboard_message(&new_input->MouseButtons[mouse_left], (GetAsyncKeyState(VK_LBUTTON) & (1 << 15)) != 0);
                    win32_process_keyboard_message(&new_input->MouseButtons[mouse_middle], (GetAsyncKeyState(VK_MBUTTON) & (1 << 15)) != 0);
                    win32_process_keyboard_message(&new_input->MouseButtons[mouse_right], (GetAsyncKeyState(VK_RBUTTON) & (1 << 15)) != 0);
                    win32_process_keyboard_message(&new_input->MouseButtons[mouse_x1], (GetAsyncKeyState(VK_XBUTTON1) & (1 << 15)) != 0);
                    win32_process_keyboard_message(&new_input->MouseButtons[mouse_x2], (GetAsyncKeyState(VK_XBUTTON2) & (1 << 15)) != 0);
                    // gamepad
                    i32 MaxControllerCount = XUSER_MAX_COUNT;
                    if (MaxControllerCount > sizeofarray(new_input->Controllers) - 1) {
                        MaxControllerCount = sizeofarray(new_input->Controllers) - 1;
                    }
                    for (int controller_index = 0; controller_index < MaxControllerCount; ++controller_index) {
                        i32 pad_controller_index = 1 + controller_index;
                        njin_game_controller *old_controller = &old_input->Controllers[pad_controller_index];
                        njin_game_controller *new_controller = &new_input->Controllers[pad_controller_index];
                        XINPUT_STATE controller_state = {0};
                        if (XInputGetState(controller_index, &controller_state) == ERROR_SUCCESS) {
                            XINPUT_GAMEPAD *pad = &controller_state.Gamepad;
                            new_controller->IsConnected = true;
                            new_controller->IsAnalogue = true;
                            vec2s input_vector = Win32ProcessXInputStickValueVector(pad->sThumbLX, pad->sThumbLY);
                            // log("input_vector: {%f, %f}                           ", input_vector.x, input_vector.y);
                            new_controller->StickAverage.x = input_vector.x;
                            new_controller->StickAverage.z = input_vector.y;
                            // new_controller->StickAverage.x = Win32ProcessXInputStickValue(pad->sThumbLX);
                            // new_controller->StickAverage.z = Win32ProcessXInputStickValue(pad->sThumbLY);
                            // log(gamelog, "LeftTrigger = %d    ", pad->bLeftTrigger);
                            // log(gamelog, "LeftTrigger = %d    ", old_controller->LeftTrigger);
                            old_controller->LeftTrigger = pad->bLeftTrigger;
                            // log(gamelog, "RightTrigger = %d    ", pad->bRightTrigger);
                            old_controller->RightTrigger = pad->bRightTrigger;
                            win32_process_xinput_digital_button(pad->wButtons, &old_controller->A, XINPUT_GAMEPAD_A, &new_controller->A);
                            win32_process_xinput_digital_button(pad->wButtons, &old_controller->B, XINPUT_GAMEPAD_B, &new_controller->B);
                            win32_process_xinput_digital_button(pad->wButtons, &old_controller->X, XINPUT_GAMEPAD_X, &new_controller->X);
                            win32_process_xinput_digital_button(pad->wButtons, &old_controller->Y, XINPUT_GAMEPAD_Y, &new_controller->Y);
                            win32_process_xinput_digital_button(pad->wButtons, &old_controller->Up, XINPUT_GAMEPAD_DPAD_UP, &new_controller->Up);
                            win32_process_xinput_digital_button(pad->wButtons, &old_controller->Down, XINPUT_GAMEPAD_DPAD_DOWN, &new_controller->Down);
                            win32_process_xinput_digital_button(pad->wButtons, &old_controller->Left, XINPUT_GAMEPAD_DPAD_LEFT, &new_controller->Left);
                            win32_process_xinput_digital_button(pad->wButtons, &old_controller->Right, XINPUT_GAMEPAD_DPAD_RIGHT, &new_controller->Right);
                            win32_process_xinput_digital_button(pad->wButtons, &old_controller->Start, XINPUT_GAMEPAD_START, &new_controller->Start);
                            win32_process_xinput_digital_button(pad->wButtons, &old_controller->Back, XINPUT_GAMEPAD_BACK, &new_controller->Back);
                            win32_process_xinput_digital_button(pad->wButtons, &old_controller->LeftThumb, XINPUT_GAMEPAD_LEFT_THUMB, &new_controller->LeftThumb);
                            win32_process_xinput_digital_button(pad->wButtons, &old_controller->RightThumb, XINPUT_GAMEPAD_RIGHT_THUMB, &new_controller->RightThumb);
                            win32_process_xinput_digital_button(pad->wButtons, &old_controller->LeftShoulder, XINPUT_GAMEPAD_LEFT_SHOULDER, &new_controller->LeftShoulder);
                            win32_process_xinput_digital_button(pad->wButtons, &old_controller->RightShoulder, XINPUT_GAMEPAD_RIGHT_SHOULDER, &new_controller->RightShoulder);
                            // win32_process_xinput_digital_button(pad->wButtons, &old_controller->LeftTrigger, XINPUT_GAMEPAD_RIGHT_, &new_controller->LeftShoulder);
                            // win32_process_xinput_digital_button(pad->wButtons, &old_controller->RightTrigger, XINPUT_GAMEPAD_RIGHT_SHOULDER, &new_controller->RightShoulder);
                        } else {
                            // controller unavailable
                            new_controller->IsConnected = false;
                        }
                        // log(gamelog, "new=%p old=%p gameinput=%p new_mouse=(%d,%d) game_mouse=(%d,%d)", new_input, old_input, gameinput, new_input->MousePos.x, new_input->MousePos.y, gameinput->MousePos.x, gameinput->MousePos.y);
                    }
                    if (window_was_active != window_is_active) {
                        if (!window_is_active) { // lost focus
                            win32_input_reset(new_input);
                            win32_raw_mouse_set_nolegacy(window_handle, false);
                        } else { // gained focus
                            win32_input_reset(new_input);
                            win32_raw_mouse_set_nolegacy(window_handle, true);
                        }
                        window_was_active = window_is_active;
                    }
                    // gameinput = new_input;
                    // log("paused = %d", paused);
                    if (!paused) {
                        gameclocks.timeelapsed = GetTickCount64();
                        u64 time_to_wait = cast(u64, (gameclocks.fixedtimestep * 1000.f) - cast(f32, GetTickCount64() - time_previous_frame));
#ifndef VSYNC
                        if (time_to_wait > 10000) { 
                            // printf("time to wait is too big = %llu\n", time_previous_frame);
                            time_to_wait = 0; 
                        }
                        if (time_to_wait > 0) {
                            Sleep(time_to_wait);
                        }
                        // ^this is not good since it gives 0.016000s and not 0.016666s or, 16.000ms and not 16.666ms
                        // because of sleep being in ms and not ns?
#endif
                        // f32 calculateddeltatime = cast(f32, GetTickCount64() - time_previous_frame) / 1000.f;
                        // printf("gettickcount64()    = %llu                             \n", GetTickCount64());
                        // printf("time_previous_frame = %llu                             \n", time_previous_frame);
                        // printf("GetTickCount64() - time_previous_frame = %f                               \n", cast(f32, GetTickCount64()) - cast(f32, time_previous_frame));
                        // printf("time_to_wait        = %llu                             \n", time_to_wait);
                        // printf("calculateddeltatime = %f                               \n", calculateddeltatime);
                        // printf("\n");
                        // gameclocks.deltatime = calculateddeltatime;
#ifdef VSYNC
                        // could go fixed timestep with VSync
                        gameclocks.deltatime = gameclocks.fixedtimestep;
#else
                        // or variable timestep with ms precision (0.16000)
                        gameclocks.deltatime = cast(f32, GetTickCount64() - time_previous_frame) / 1000.f;
                        // gameclocks.fixedtimestep = gameclocks.deltatime;
#endif
                        // timestep messes with animation system gameplay
                        // might have to switch to integers for animation playback
                        // could be better handled for 60/120/unlimited framerates

                        // log("deltatime.deltatime = %f", cast(f32, GetTickCount64() - time_previous_frame) / 1000.f);
                        // log("sizeof(DWORD) = %llu", sizeof(DWORD));
                        // log("sizeof(unsigned long) = %llu", sizeof(unsigned long));
                        // log("sizeof(i32) = %llu", sizeof(i32));
                        // log("GetTickCount64() = %llu", GetTickCount64());
                        // log("time_previous_frame = %llu", time_previous_frame);
                        // log("GetTickCount64() - time_previous_frame = %llu", GetTickCount64() - time_previous_frame);
                        if (gameclocks.deltatime > gameclocks.fixedtimestep - 1) {
                            gameclocks.deltatime = gameclocks.fixedtimestep;
                        }
                        // for (i32 i = 0; i < 1000000000; i++) { i32 x = i * i + 12031; }

                        time_previous_frame = GetTickCount64();

                        njin_viewport gameviewport = { render_window.rect.right, render_window.rect.bottom };
                        njin_frame(&game_memory, gameclocks, new_input, gameviewport, gamelog, &game_framebuffer_payload);
                        SwapBuffers(hdc);

                        LARGE_INTEGER EndCounter;
                        QueryPerformanceCounter(&EndCounter);
                        i64 CounterElapsed = EndCounter.QuadPart - LastCounter.QuadPart;
                        f64 MSPerFrame = (1000 * (f64)CounterElapsed) / (f64)PerfCountFrequency;
                        // log(gamelog, "njin: FPS  = %f            ", 1000.f / MSPerFrame);
                        // log(gamelog, "njin: MS/F = %f            ", MSPerFrame);

                        njin_input *temp = new_input;
                        new_input = old_input;
                        old_input = temp;

                        logClear(gamelog);
                        LastCounter = EndCounter;

    //                    if(!paused) {
    //                        LARGE_INTEGER WorkCounter = Win32GetWallClock();
    //                        f32 WorkSecondsElapsed = Win32GetSecondsElapsed(LastCounter, WorkCounter);
    //                        printf("WorkSecondsElapsed = %f\n", WorkSecondsElapsed);
    //                        
    //                        // TODO(casey): NOT TESTED YET!  PROBABLY BUGGY!!!!!
    //                        f32 SecondsElapsedForFrame = WorkSecondsElapsed;
    //                        if(SecondsElapsedForFrame < TargetSecondsPerFrame) {
    //                            if(SleepIsGranular) {
    //                                DWORD SleepMS = (DWORD)(1000.0f * (TargetSecondsPerFrame - SecondsElapsedForFrame));
    //                                printf("SleepMS: %lu\n", SleepMS);
    //                                if(SleepMS > 0) {
    //                                    Sleep(SleepMS);
    //                                }
    //                            }
    //                            
    //                            f32 TestSecondsElapsedForFrame = Win32GetSecondsElapsed(LastCounter, Win32GetWallClock());
    //                            if(TestSecondsElapsedForFrame < TargetSecondsPerFrame) {
    //                                // TODO(casey): LOG MISSED SLEEP HERE
    //                            }
    //                            
    //                            while(SecondsElapsedForFrame < TargetSecondsPerFrame) {
    //                                SecondsElapsedForFrame = Win32GetSecondsElapsed(LastCounter, Win32GetWallClock());
    //                            }
    //                        }
    //                        else {
    //                            // TODO(casey): MISSED FRAME RATE!
    //                            // TODO(casey): Logging
    //                        }
    //                    }

    ////                    i64 EndCycleCount = __rdtsc();
    ////                    LARGE_INTEGER EndCounter = Win32GetWallClock();
    ////                    // FlipWallClock = Win32GetWallClock();
    ////                    i64 CounterElapsed = EndCounter.QuadPart - LastCounter.QuadPart;
    ////
    ////                    f32 MSPerFrame = (((1000.0f*(f32)CounterElapsed) / (f32)PerfCountFrequency));
    ////                    LastCounter = EndCounter;
    ////                    
    ////                    u64 CyclesElapsed = EndCycleCount - LastCycleCount;
    ////                    LastCycleCount = EndCycleCount;
    ////
    ////                    f64 Fps = (f64)PerfCountFrequency / (f64)CounterElapsed;
    ////                    f64 Mcpf = (f64)CyclesElapsed / (1000.f * 1000.f);
    ////#if 0
    ////                    // printf("njin stats:\n");
    ////                    log("MSPF: %f FPS: %f MCPF: %f", MSPerFrame, Fps, Mcpf);
    ////                    // printf("\n");
    ////#endif
    ////                    f32 MeasuredSecondsPerFrame = Win32GetSecondsElapsed(LastCounter, EndCounter);
    ////                    f32 ExactTargetFramesPerUpdate = MeasuredSecondsPerFrame * (f32)gameclocks.framespersecond;
    ////                    u32 NewExpectedFramesPerUpdate = (u32)RoundReal32ToInt32(ExactTargetFramesPerUpdate);
    ////                    ExpectedFramesPerUpdate = NewExpectedFramesPerUpdate;
    ////                    
    ////                    TargetSecondsPerFrame = MeasuredSecondsPerFrame;
    ////                    
    ////                    LastCounter = EndCounter;

                    }
                }
            printf("njin: shut down\n");
            } else {
                MessageBox(NULL, TEXT("Memory Allocation Failure!"), window_title, MB_ICONERROR);
                return 0;
            }
        } else {
            MessageBox(NULL, TEXT("Window Creation Failure!"), window_title, MB_ICONERROR);
            return 0;
        }
	} else {
		MessageBox(NULL, TEXT("Class Registration Failure!"), window_title, MB_ICONERROR);
		return 0;
    }
	return message.wParam;
}
#include <Array.c>
#include <Map.c>
