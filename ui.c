#include "ui.h"


#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <wctype.h>
#include "queue.h"
/*int chatY, chatX;
int inputY, inputX;
WINDOW *chatBox;
WINDOW *inputBox;*/
#define BACKSPACE_CHAR1 127
#define BACKSPACE_CHAR2 8

UI* initUI(){
	UI* myui;
	myui = (UI*)malloc(sizeof(UI));
	initscr();
	cbreak();
	noecho();
	curs_set(1);
	int tmpLines, tmpCols;
	getmaxyx(stdscr, tmpLines, tmpCols);
	int inputHeight = 3;
	int chatHeight = tmpLines - 3;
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
	scrollok(myui->chatBox, TRUE); // turn auto-scroll on
	scrollok(myui->inputBox, TRUE);
	keypad(myui->inputBox, TRUE);
	mvwprintw(myui->inputBox, 1, 1, ">");
	myui->sendQueue = queueInit(10);
	myui->recvQueue = queueInit(10);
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
	set_escdelay(25);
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
		ret = wget_wch(myui->inputBox, &wch);
		if(ret == KEY_BACKSPACE && i > 0){
			
			i--;
			int chWidth = wcwidth(inputBuf[i]);
			curX -= chWidth;
			inputBuf[i] = ' ';
			boxClear(myui->inputBox);
			mvwaddwstr(myui->inputBox, 1, 2, inputBuf);

			wmove(myui->inputBox, 1, curX);
			//wrefresh(myui->inputBox);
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
			if((wch == BACKSPACE_CHAR1 || wch == BACKSPACE_CHAR2) && i > 0){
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
			}
			if(i < 255 && wch != '\n'){
				if(iswprint(wch))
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
				boxClear(myui->inputBox);
				//wrefresh(myui->inputBox);
				inputBuf[i] = L'\0';
				//save message to sendQueue
				queuePush(myui->sendQueue, inputBuf);
				i = 0;
				curX = 2;
				wmove(myui->inputBox, 1, 2);
				//wrefresh(myui->inputBox);
			}
		}else if(ret == KEY_CODE_YES){

		}else if(ret == 27){
			return;
		}else if(ret == ERR){
			if(queueIsEmpty(myui->recvQueue) == 0){
				while(1){
					wchar_t* msg = queuePop(myui->recvQueue);
					if(!msg) break;
					uiAddMessage(myui, msg);
					free(msg);
					if(queueIsEmpty(myui->recvQueue) == 0)
						break;
				}
			}
		}
		wnoutrefresh(myui->chatBox);
		int y, x;
		getyx(myui->inputBox, y, x);
		wmove(myui->inputBox, y, x);
		wnoutrefresh(myui->inputBox);
		doupdate();
		//usleep(5000);
	}
}
void uiAddMessage(UI* myui, wchar_t *msg){
	//int y, x;
	//getyx(myui->inputBox, y, x);
	//wprintw(myui->chatBox, "%s\n", msg);
	waddwstr(myui->chatBox, msg);
	waddch(myui->chatBox, L'\n');
	//wnoutrefresh(myui->chatBox);
	wmove(myui->inputBox, 1, 2);
	//wnoutrefresh(myui->inputBox);
}

void destroyUI(UI* myui){
	queueDestory(myui->sendQueue);
	queueDestory(myui->recvQueue);
	endwin();
	free(myui);
}