#include <ncursesw/curses.h>
#include "stack.h"
#include "ui.h"

#include <ctype.h>
#include <signal.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <wchar.h>
#include <wctype.h>
#include "queue.h"
/*int chatY, chatX;
int inputY, inputX;
WINDOW *chatBox;
WINDOW *inputBox;*/
#define BACKSPACE_CHAR1 127
#define BACKSPACE_CHAR2 8

bool termChanged = false;

UI* initUI(){
	UI* myui;
	myui = (UI*)malloc(sizeof(UI));
	initscr();
	raw();
	noecho();
	curs_set(1);
	int tmpLines, tmpCols;
	getmaxyx(stdscr, tmpLines, tmpCols);
	int inputHeight = 3;
	int chatHeight = tmpLines - 3;
	myui->mode = DEFAULT;
	myui->chatBox = newwin(chatHeight, tmpCols, 0, 0);
	myui->inputBox = newwin(inputHeight, tmpCols, chatHeight, 0);
	getmaxyx(myui->chatBox, myui->chatLines, myui->chatCols);
	getmaxyx(myui->inputBox, myui->inputLines, myui->inputCols);
	getyx(myui->chatBox, myui->chatY, myui->chatX);
	getyx(myui->inputBox, myui->inputY, myui->inputX);
	box(myui->chatBox, 0, 0);
	box(myui->inputBox, 0, 0);
	idlok(myui->chatBox, TRUE);
	idlok(myui->inputBox, TRUE);
	//scrollok(myui->chatBox, TRUE); // turn auto-scroll on
	//scrollok(myui->inputBox, TRUE);
	keypad(myui->inputBox, TRUE);
	mvwprintw(myui->inputBox, 1, 1, ">");
	myui->sendQueue = queueInit(10);
	myui->recvQueue = queueInit(10);
	myui->txtBuf = queueInit(1000);
	myui->s = stackInit(260/myui->chatCols);
	atomic_init(&myui->running, true);
	wrefresh(myui->chatBox);
	wrefresh(myui->inputBox);
	
	return myui;
}
void boxClear(WINDOW* mybox){   //clear the whole window
	int height,width;
	getmaxyx(mybox, height, width);
	for(int i = 1 ; i < height-1; i++)
		for(int j = 1; j < width-1; j++)
			mvwaddch(mybox, i, j, ' ');
}

void handleUI(UI* myui){
	
	keypad(myui->inputBox, TRUE);
	set_escdelay(50);
	wtimeout(myui->inputBox, 50);
	leaveok(myui->chatBox, TRUE);
	//wint_t inputBuf[256];
	wint_t wch;
	int ret;
	int i = 0;
	int curX = 2;
	wint_t inputBuf[256];
	inputBuf[0] = L'\0';
	while(1){
		signal(SIGWINCH, handleWinChange);
		if(atomic_load(&myui->running) == false) break;
		
		if(termChanged == true){
			resizeUI(myui);
			redrawChatbox(myui);
			termChanged = false;
		}

		ret = wget_wch(myui->inputBox, &wch);
		if((ret == KEY_CODE_YES)&&(wch == KEY_BACKSPACE) && i > 0){
			
			i--;
			int chWidth = wcwidth(inputBuf[i]);
			curX -= chWidth;
			inputBuf[i] = L' ';
			boxClear(myui->inputBox);
            mvwprintw(myui->inputBox, 1, 1, ">");
            inputBuf[i+1] = L'\0';
			mvwaddwstr(myui->inputBox, 1, 2, inputBuf);

			wmove(myui->inputBox, 1, curX);
			//wrefresh(myui->inputBox);
		}else if(ret == KEY_CODE_YES){
			//printf("mode=%d bottom=%d tail=%d\n",myui->mode, myui->bottomMsg, myui->txtBuf->tail);
			if(wch == KEY_PPAGE){
				if(myui->mode == DEFAULT)
					myui->mode = REVIEW;
				if(myui->bottomMsg != myui->txtBuf->head)
					myui->bottomMsg--;
				redrawChatbox(myui);
			}
			if(wch == KEY_NPAGE){
				if(myui->mode == DEFAULT)
					myui->mode = REVIEW;
				if(myui->bottomMsg != myui->txtBuf->tail-1){
					myui->bottomMsg++;	
				}else{
					myui->mode = DEFAULT;
				}
				redrawChatbox(myui);
			}
		}else if(ret == KEY_ENTER){
			//todo: send message
			boxClear(myui->inputBox);
			wrefresh(myui->inputBox);
			inputBuf[i] = L'\0';
			//save message to sendQueue
			queuePush(myui->sendQueue, inputBuf);
			i = 0;
			curX = 2;
			mvwprintw(myui->inputBox, 1, 1, ">");
			wmove(myui->inputBox, 1, curX);
			//wrefresh(myui->inputBox);
			//break;
		}else if(ret == OK){ // if input char is a text character.
			if((wch == BACKSPACE_CHAR1 || wch == BACKSPACE_CHAR2 || wch == KEY_DC||wch==8||wch==L'\x7f') && i > 0){
				i--;
				int chWidth = wcwidth(inputBuf[i]);
				curX -= chWidth;
				inputBuf[i] = L' ';
				boxClear(myui->inputBox);
				mvwprintw(myui->inputBox, 1, 1, ">");
				inputBuf[i+1] = L'\0';
				mvwaddwstr(myui->inputBox, 1, 2, inputBuf);
				wmove(myui->inputBox, 1, curX);
				//wrefresh(myui->inputBox);
			}else if(i < 255 && wch != '\n'){
				if(iswprint(wch) && wcslen(inputBuf) < (size_t)myui->inputCols-4)
					inputBuf[i] = wch;
				else
					continue;
				boxClear(myui->inputBox);
				mvwprintw(myui->inputBox, 1, 1, ">");
				inputBuf[i+1] = L'\0';
				mvwaddwstr(myui->inputBox, 1, 2, inputBuf);
				int chWidth = wcwidth(wch);
				curX += chWidth;
				wmove(myui->inputBox, 1, curX);
				//wrefresh(myui->inputBox);
				i++;
			}else if(wch == '\n'){
				//todo: send message
				myui->mode = DEFAULT;
				boxClear(myui->inputBox);
				//wrefresh(myui->inputBox);
				inputBuf[i] = L'\0';
				//save message to sendQueue
				queuePush(myui->sendQueue, inputBuf);
				i = 0;
				curX = 2;
				wmove(myui->inputBox, 1, 2);
				//wrefresh(myui->inputBox);
			}else if(wch == 27){
                 myui->mode = DEFAULT;
            }
		}else if(ret == ERR){
			if(queueIsEmpty(myui->recvQueue) == 0){
				if(myui->mode == DEFAULT){
					while(1){
						wchar_t* msg = queuePop(myui->recvQueue);
						if(!msg) break;
						uiAddMessage(myui, msg);
						//free(msg);
						redrawChatbox(myui);
						if(queueIsEmpty(myui->recvQueue) == 0)
							break;
					}
				}
			}
		}
		wnoutrefresh(myui->chatBox);
		wnoutrefresh(myui->inputBox);
		doupdate();
		//int y, x;
		//getyx(myui->inputBox, y, x);
		//wmove(myui->inputBox, y, x);
		//usleep(5000);
	}
}
void uiAddMessage(UI* myui, wchar_t *msg){
	
	queuePush(myui->txtBuf, msg);
	myui->bottomMsg = myui->txtBuf->tail-1;
	//int y, x;
	//getyx(myui->inputBox, y, x);
	//wprintw(myui->chatBox, "%s\n", msg);
	//int y, x;
	//getyx(myui->chatBox, y, x);
	//wmove(myui->chatBox, y, x+1);
	//waddwstr(myui->chatBox, msg);
	//waddch(myui->chatBox, L'\n');
	//wnoutrefresh(myui->chatBox);
	
	//wnoutrefresh(myui->inputBox);
}

void redrawChatbox(UI* myui){
	if(queueIsEmpty(myui->txtBuf) == 1)
		return;
	//int visHeight = myui->chatLines - 2;
	int y = myui->chatLines-2;
	int visWidth = myui->chatCols - 3;
	int i = myui->bottomMsg;
	wchar_t* curLine;
	wchar_t* tmp;
	boxClear(myui->chatBox);
	while(y > 0){
		curLine = myui->txtBuf->buf[i];
		//int len = 0;
		int w = 0;
		int offset = 0;
		if(wcswidth(curLine, wcslen(curLine)) < visWidth){
			///wprintf(L"%s\n", curLine);
			mvwaddwstr(myui->chatBox, y, 1, curLine);
			y--;
		}else{
			for(size_t x = 0; x < wcslen(curLine); x++){
				if(w > visWidth){
					x--;
					wchar_t* sub = (wchar_t*)malloc(sizeof(wchar_t)*(visWidth+2));
					wmemcpy(sub, curLine+offset, x-offset);
					sub[x-offset] = L'\0'; 
					offset = x;
					stackPush(myui->s, sub);
					w = 0;
				}else if(w == visWidth ||  x == wcslen(curLine)-1){
					wchar_t* sub = (wchar_t*)malloc(sizeof(wchar_t)*(visWidth+2));
					wmemcpy(sub, curLine+offset, x-offset);
					sub[x-offset] = L'\0'; 
					offset = x+1;
					stackPush(myui->s, sub);
					w = 0;
				}
				w += wcwidth(curLine[x]);
			}
			while(stackIsEmpty(myui->s) == false && y > 0){
				tmp = stackPop(myui->s);
				if(tmp == NULL) break;
				mvwaddwstr(myui->chatBox, y, 1, tmp);
				free(tmp);
				y--;
			}
			clearStack(myui->s);
			
		}
		if(i == myui->txtBuf->head) break;
		else i = (i-1 + myui->txtBuf->size) % myui->txtBuf->size;
	}
	/*if(myui->bottomMsg != myui->txtBuf->head){
		myui->bottomMsg --;
	}*/
	//curLine = NULL;
	//tmp = NULL;
	wmove(myui->inputBox, 1, 2);
}
void resizeUI(UI* myui){
	endwin();
	refresh();
	clear();
	int newY, newX;
	resize_term(0, 0);
	clearok(stdscr, true);
	getmaxyx(stdscr, newY, newX);
	int inputHeight = 3;
	int chatHeight = newY - inputHeight;
	wresize(myui->chatBox, chatHeight, newX);
	wresize(myui->inputBox, inputHeight, newX);
	mvwin(myui->chatBox, 0, 0);
	mvwin(myui->inputBox, chatHeight, 0);
	werase(myui->chatBox);
	box(myui->chatBox, 0, 0);
	werase(myui->inputBox);
	box(myui->inputBox, 0, 0);
	getmaxyx(myui->chatBox, myui->chatLines, myui->chatCols);
	getmaxyx(myui->inputBox, myui->inputLines, myui->inputCols);
	getyx(myui->chatBox, myui->chatY, myui->chatX);
	getyx(myui->inputBox, myui->inputY, myui->inputX);

	idlok(myui->chatBox, TRUE);
	idlok(myui->inputBox, TRUE);
	keypad(myui->inputBox, TRUE);
	set_escdelay(50);
	wtimeout(myui->inputBox, 50);
	leaveok(myui->chatBox, TRUE);
	mvwprintw(myui->inputBox, 1, 1, ">");
	destroyStack(myui->s);
	myui->s = stackInit(260/myui->chatCols);
	wnoutrefresh(myui->chatBox);
	wnoutrefresh(myui->inputBox);
	//doupdate();
}
void handleWinChange(int sig){
	
	termChanged = true;
}
void destroyUI(UI* myui){
	queueDestory(myui->sendQueue);
	queueDestory(myui->recvQueue);
	destroyStack(myui->s);
	endwin();
	free(myui);
}
