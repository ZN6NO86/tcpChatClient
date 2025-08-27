
#ifndef UI_H
#define UI_H
//#include "ringBuf.h"
#define _XOPEN_SOURCE_EXTENDED 1 
#include <ncursesw/curses.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include <stdatomic.h>
#include "queue.h"
#include "stack.h"
typedef enum {
	DEFAULT = 0,
	REVIEW = 1,
	QUIT = 2
}MODE;
typedef struct ui{
	WINDOW *chatBox;
	WINDOW *inputBox;
	//RINGBUF* recvQueue;
	//RINGBUF* msgBuf;
	MSG_QUEUE* sendQueue;
	MSG_QUEUE* recvQueue;
    MSG_QUEUE* txtBuf;
    MSG_STACK* s;
	int chatY, chatX; //cursor
	int inputY, inputX; //cursor
	int chatLines, chatCols;
	int inputLines, inputCols;
	int bottomMsg; 
	MODE mode;
	atomic_bool running;
}UI;

//private:
void boxClear(WINDOW* mybox);
//public:
UI* initUI();
void handleUI(UI* myui);
void uiAddMessage(UI* myui, wchar_t *msg);
void destroyUI(UI* myui);
void redrawChatbox(UI* myui);
void handleWinChange(int sig);
void resizeUI(UI* myui);
#endif //UI_H
