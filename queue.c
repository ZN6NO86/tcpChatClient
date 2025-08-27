#define _XOPEN_SOURCE 700
#define _POSIX_C_SOURCE 200809L
#include "queue.h"
#include <bits/pthreadtypes.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <wchar.h>
#include <wctype.h>
#include <pthread.h>

MSG_QUEUE* queueInit(int size){
	MSG_QUEUE* q = (MSG_QUEUE*)calloc(1, sizeof(MSG_QUEUE));
	q->buf = (wchar_t**)calloc(size, sizeof(wchar_t*)*size);
	q->size = size;
	q->head = 0;
	q->tail = 0;
	q->cnt = 0;
	pthread_mutexattr_t attr;
	pthread_mutexattr_init(&attr);
	pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_ERRORCHECK_NP);
	pthread_mutex_init(&q->mtx, &attr);
	pthread_mutexattr_destroy(&attr);
	return q;
}
int queueIsEmpty(MSG_QUEUE *q){
	if(q->cnt == 0)
		return 1;
	else
		return 0;
}
void queuePush(MSG_QUEUE* q, wchar_t* line){
	if(!q) return;
	pthread_mutex_lock(&q->mtx);
	if(q->buf[q->tail] != NULL)
		free(q->buf[q->tail]);
	size_t len = wcslen(line);
	wchar_t* newMsg = (wchar_t*)malloc(sizeof(wchar_t)*(len+1));
	if(!newMsg) {
		pthread_mutex_unlock(&q->mtx);
		return;
	}
	wcscpy(newMsg, line);
	q->buf[q->tail] = newMsg;
	q->tail = (q->tail+1)%q->size;
	if(q->cnt == q->size)
		q->head = (q->head+1)%q->size;
	else
	  q->cnt++; 
	pthread_mutex_unlock(&q->mtx);
}
wchar_t* queuePop(MSG_QUEUE* q){
	if(!q) return NULL;
	pthread_mutex_lock(&q->mtx);
	wchar_t* p = NULL;
	if(q->buf[q->head] != NULL){
		p = q->buf[q->head];
		q->buf[q->head] = NULL;
		q->head = (q->head+1)%q->size;
		q->cnt--;
	}
	pthread_mutex_unlock(&q->mtx);
	return p;
}
void queueDestory(MSG_QUEUE *q){
	if(!q) return;
	for(int i = 0; i < q->size; i++){
		free(q->buf[i]);
	}
	free(q->buf);
	pthread_mutex_destroy(&q->mtx);
	free(q);
}
