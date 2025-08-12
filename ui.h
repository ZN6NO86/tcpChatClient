
#ifndef UI_H
#define UI_H
#define _XOPEN_SOURCE_EXTENDED 1 
#include <ncursesw/curses.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
typedef struct ui{
	WINDOW *chatBox;
	WINDOW *inputBox;
	int chatY, chatX; //cursor
	int inputY, inputX; //cursor
	int chatLines, chatCols;
	int inputLines, inputCols; 
}UI;
//private:
void boxClear(WINDOW* mybox);
//public:
UI* initUI();
int inputText(UI* myui, wint_t* inputBuf);
void uiAddMessage(UI* myui, char *buffer);
void destroyUI(UI* myui);
#endif //UI_H
