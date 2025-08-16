
#ifndef UI_H
#define UI_H
//#include "ringBuf.h"
#define _XOPEN_SOURCE_EXTENDED 1 
#include <ncursesw/curses.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include "queue.h"
typedef struct ui{
	WINDOW *chatBox;
	WINDOW *inputBox;
	//RINGBUF* recvQueue;
	//RINGBUF* msgBuf;
	MSG_QUEUE* sendQueue;
	MSG_QUEUE* recvQueue;
	int chatY, chatX; //cursor
	int inputY, inputX; //cursor
	int chatLines, chatCols;
	int inputLines, inputCols; 
}UI;
//private:
void boxClear(WINDOW* mybox);
//public:
UI* initUI();
void handleUI(UI* myui);
void uiAddMessage(UI* myui, wchar_t *msg);
void destroyUI(UI* myui);
#endif //UI_H
