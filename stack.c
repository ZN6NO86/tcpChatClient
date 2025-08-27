#include "stack.h"
#include <curses.h>
#include <stdbool.h>
#include <stdlib.h>
#include <wchar.h>

MSG_STACK* stackInit(int size){
	MSG_STACK* s = (MSG_STACK*)malloc(sizeof(MSG_STACK));
	s->stack = (wchar_t**)malloc(sizeof(wchar_t*)*size);
	s->size = size;
	s->head = 0;
	s->cnt = 0;
	return s;
}
bool stackIsEmpty(MSG_STACK* s){
	if(s->cnt == 0) return true;
	else return false;
}
void stackPush(MSG_STACK* s, wchar_t* line){
	if(stackIsEmpty(s)){
		s->stack[s->head] = line; 
	}else{
		s->stack[++s->head] = line;
	}
	s->cnt++;
}
wchar_t* stackPop(MSG_STACK* s){
	if(stackIsEmpty(s)) return NULL;
	
	wchar_t* p = s->stack[s->head];
	s->stack[s->head] = NULL;
	if(s->head!=0) s->head--;
	s->cnt--;
	return p;
}

void clearStack(MSG_STACK* s){
	while(stackIsEmpty(s) == false){
		free(s->stack[s->head]);
		stackPop(s);
	}
}
void destroyStack(MSG_STACK* s){
	if(!s) return;
	clearStack(s);
	free(s->stack);
	free(s);
}
