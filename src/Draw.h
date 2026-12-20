#pragma once
#include <windows.h>

namespace draw {
	extern HWND hwnd;
	extern int W, H;
	extern bool interactive;

	bool create();
	void destroy();
	bool begin(HWND game);
	void end();
	void setInteractive(bool on);

	void text(int x, int y, COLORREF c, const char* s);
	void textBig(int x, int y, COLORREF c, const char* s);
	void rect(int l, int t, int r, int b, COLORREF c);
	void fill(int l, int t, int r, int b, COLORREF c);
	void line(int x1, int y1, int x2, int y2, COLORREF c);
	void circle(int x, int y, int r, COLORREF c);

	int mouseX();
	int mouseY();
	bool hit(int l, int t, int r, int b);
	bool click();

	bool checkbox(int x, int y, const char* label, bool& v);
	bool slider(int x, int y, int w, const char* label, float& v, float lo, float hi, int id);
	bool sliderInt(int x, int y, int w, const char* label, int& v, int lo, int hi, int id);
	bool button(int x, int y, int w, int h, const char* label, bool active = false);
}