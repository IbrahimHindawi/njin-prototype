#define UNICODE

#include <windows.h>
#include <tchar.h>

#define CORE_IMPL
#include <core.h>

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

TCHAR szAppName[] = TEXT("Hello, Win64!");

LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);

#define _CONSOLE
#ifdef _CONSOLE
int main(int argc, char* argv[]) {
#else
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR szCmdLine, int nShowCmd) {
#endif
	printf("njin initialized\n");
	int cxScreen = GetSystemMetrics(SM_CXSCREEN);
	int cyScreen = GetSystemMetrics(SM_CYSCREEN);
	// MessageBoxPrintf(TEXT("ScreenSize"), TEXT("The screen is %i x %i pixels."), cxScreen, cyScreen);
	// MessageBoxPrintf(str, TEXT("number %i"), 8);
	// MessageBox(NULL, TEXT("njin"), TEXT("njin init"), 0);
	HWND hwnd;
	MSG msg;
#ifdef _CONSOLE
	HINSTANCE hInstance = GetModuleHandle(NULL);
	int nShowCmd = 10;
#endif
	WNDCLASS wndclass = {0};
	wndclass.style = CS_HREDRAW | CS_VREDRAW;
	wndclass.lpfnWndProc = WndProc;
	wndclass.cbClsExtra = 0;
	wndclass.cbWndExtra = 0;
	wndclass.hInstance = hInstance;
	wndclass.hIcon = LoadIcon(NULL, IDI_APPLICATION);
	wndclass.hCursor = LoadCursor(NULL, IDC_ARROW);
	wndclass.hbrBackground = (HBRUSH)GetStockObject(DKGRAY_BRUSH);
	wndclass.lpszMenuName = NULL;
	wndclass.lpszClassName = szAppName;
	if (!RegisterClass(&wndclass)) {
		MessageBox(NULL, TEXT("Class Registration Failure."), szAppName, MB_ICONERROR);
		return 0;
	}
	hwnd = CreateWindow(szAppName, szAppName, WS_OVERLAPPEDWINDOW,
		CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, NULL, NULL, hInstance, NULL);
	ShowWindow(hwnd, nShowCmd);
	UpdateWindow(hwnd);
	while (GetMessage(&msg, NULL, 0, 0)) {
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}
	return msg.wParam;
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
	static int cxChar;
	static int cxCaps;
	static int cyChar;
	HDC hdc;
	PAINTSTRUCT ps;
	RECT rect;
	LPCWSTR s = TEXT("njin::initalized");
	TEXTMETRIC tm;
	switch (message)
	{
	case WM_CREATE:
		// PlaySound(TEXT("hellowin.wav"), NULL, SND_FILENAME | SND_ASYNC);
		hdc = GetDC(hwnd);
		GetTextMetrics(hdc, &tm);
		cxChar = tm.tmAveCharWidth;
		cxCaps = (tm.tmPitchAndFamily & 1 ? 3 : 2) * cxChar / 2;
		cyChar = tm.tmHeight + tm.tmExternalLeading;
		ReleaseDC(hwnd, hdc);
		return 0;
	// case WM_SYSKEYDOWN:
	// case WM_SYSKEYUP:
	// case WM_SYSCHAR:
	case WM_KEYUP:
	case WM_CHAR:
	case WM_DEADCHAR:
	case WM_KEYDOWN:
		switch (wParam)
		{
		case VK_SPACE: printf("Space\n"); break;
		case VK_SHIFT: printf("Shift\n"); break;
		case 'w': printf("w\n"); break;
		case 'a': printf("a\n"); break;
		case 's': printf("s\n"); break;
		case 'd': printf("d\n"); break;
		default:
			break;
		}
		return 0;
	case WM_PAINT:
		hdc = BeginPaint(hwnd, &ps);
		GetClientRect(hwnd, &rect);
		// DrawText(hdc, szAppName, -1, &rect, DT_SINGLELINE | DT_CENTER | DT_VCENTER);
		TextOut(hdc, 0, cyChar * 1, s, lstrlen(s));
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
