#ifndef QUEUE_H
#define QUEUE_H

#include <stdlib.h>
#include <pthread.h>
#include <wchar.h>

typedef struct msgQueue{
	wchar_t** buf;
	int size;
	int head;
	int tail;
	int cnt;
	pthread_mutex_t mtx;
}MSG_QUEUE;

MSG_QUEUE* queueInit(int size);
int queueIsEmpty(MSG_QUEUE* q);
void queuePush(MSG_QUEUE* q, wchar_t* line);
wchar_t* queuePop(MSG_QUEUE *q);
void queueDestory(MSG_QUEUE* q);

#endif //QUEUE_H