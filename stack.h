#ifndef STACK_H
#define STACK_H
#include <curses.h>
#include <stdlib.h>
#include <stdbool.h>
typedef struct msgStack{
	wchar_t** stack;
	int size;
	int head;
	int cnt;
}MSG_STACK;
MSG_STACK* stackInit(int size);
bool stackIsEmpty(MSG_STACK* s);
void stackPush(MSG_STACK* s, wchar_t* line);
wchar_t* stackPop(MSG_STACK* s);
void clearStack(MSG_STACK* s);
void destroyStack(MSG_STACK* s);
#endif //MSG_STACK_H