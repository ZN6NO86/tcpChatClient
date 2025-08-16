#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/_pthread/_pthread_t.h>
#include <sys/_types/_socklen_t.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <errno.h>
#include <pthread.h>
#include <locale.h>
#include <wchar.h>
#include <wctype.h>
//#include "ringBuf.h"
#include "queue.h"
#include "ui.h"

#define SERVER_PORT 8008
#define SERVER_IP "127.0.0.1"
int cliSocket;
//pthread_mutex_t msgQueueLock = PTHREAD_MUTEX_INITIALIZER;
//RINGBUF* msgQueue;

typedef struct TheadArgs{
	UI* myui;
	int socketfd;
}ThreadArgs;


void sendMessage(int socketfd, wint_t* msg){
	char msgBuf[1024];
	wcstombs(msgBuf, msg, sizeof(msgBuf));
	int msgLen = strlen(msgBuf);
	int tmp = msgLen;
	char msgLenStr[4];
	int cnt = 0;
	for(int i=2; i>=0; i--){
		cnt++;
		msgLenStr[i] = (tmp % 10)+48;
		tmp /= 10;
		if(tmp == 0) break;
	}
	if(cnt != 3){
		for(int i = 0; i < cnt; i++){
			msgLenStr[i] = msgLenStr[i+(3-cnt)];
			msgLenStr[i+(3-cnt)] = 0;
		}
	}
	for(int i = cnt; i < 3; i++)
		msgLenStr[i] = '*';
	msgLenStr[3] = '\0';
	send(socketfd, msgLenStr, 3, 0);
	send(socketfd, msgBuf, msgLen, 0);
}
void sendMsg_UTF8(int socketfd, char* msg){
	int msgLen = strlen(msg);
	int tmp = msgLen;
	char msgLenStr[4];
	int cnt = 0;
	for(int i=2; i>=0; i--){
		cnt++;
		msgLenStr[i] = (tmp % 10)+48;
		tmp /= 10;
		if(tmp == 0) break;
	}
	if(cnt != 3){
		for(int i = 0; i < cnt; i++){
			msgLenStr[i] = msgLenStr[i+(3-cnt)];
			msgLenStr[i+(3-cnt)] = 0;
		}
	}
	for(int i = cnt; i < 3; i++)
		msgLenStr[i] = '*';
	msgLenStr[3] = '\0';
	send(socketfd, msgLenStr, 3, 0);
	send(socketfd, msg, strlen(msg), 0);
}
void sendCmd(int socketfd, char* cmd){
	send(socketfd, cmd, 8, 0);
}
int recvLine(int socketfd, char** msg){
	char lenCh[4];
    long len = recv(socketfd, lenCh, 3, MSG_WAITALL);
    lenCh[len] = '\0';
    int msgLen = 0;
    for(int i = 0; i < 3; i++){
        if(lenCh[i] < 48 || lenCh[i] > 57)
            break;
        msgLen += lenCh[i]-48;
        if(i == len-1)
            break;
        else if(lenCh[i+1] < 48 || lenCh[i+1] > 57)
            break;
        msgLen *= 10;
    }
    *msg = (char*)malloc(sizeof(char)*(msgLen+5));
    len = recv(socketfd, *msg, msgLen, MSG_WAITALL);
    if(len <= 0) return -1;
    (*msg)[msgLen] = '\0';
    return msgLen;
}
void *sendThread(void* args){
	ThreadArgs* sendArgs = (ThreadArgs*) args;
	while(1){

		if(queueIsEmpty(sendArgs->myui->sendQueue) == 1)
			continue;
		wchar_t* msg = queuePop(sendArgs->myui->sendQueue);
		sendMessage(sendArgs->socketfd, msg);
		free(msg);
	}
	return NULL;
}
void *recvThread(void* args){
	ThreadArgs* recvArgs = (ThreadArgs*)args;
	char *msg;
	while(1){
		int msgLen = recvLine(recvArgs->socketfd, &msg);
		if(msgLen < 0){
			// connect shut down
			break;
		}
		wchar_t* wMsg = (wchar_t*)malloc(sizeof(wchar_t)*(msgLen+1));
		mbstowcs(wMsg, msg, msgLen+1);
		//wMsg[wcslen(wMsg)] = L'\0';
		queuePush(recvArgs->myui->recvQueue, wMsg); 
		//pthread_mutex_lock(&msgQueueLock);
		//uiAddMessage(recvArgs->myui, msg);// TODO: append message to buffer
		//bufPush(msgQueue, wMsg);
		//pthread_mutex_unlock(&msgQueueLock);
		free(msg);
		msg = NULL;
	}
	return NULL;
}

int recvCmd(int socketfd, char* cmd){
    long len = recv(socketfd, cmd, 8, MSG_WAITALL);
    if(len <= 0) return -1;
    cmd[len] = '\0';
    return 1;
}
int connectToServer(const char *ip, int port){
	int socketfd;
	struct sockaddr_in serverAddr;
	socketfd = socket(AF_INET, SOCK_STREAM, 0);
	if(socketfd < 0){
		perror("socket");
		return -1;
	}
	memset(&serverAddr, 0, sizeof(serverAddr
		));
	serverAddr.sin_family = AF_INET;
	serverAddr.sin_port = htons(port);
	if(inet_pton(AF_INET, "127.0.0.1", &serverAddr.sin_addr) <= 0){
		perror("inet_pton");
		close(socketfd);
		return -1;
	}
	if(connect(socketfd, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) < 0){
		perror("connect");
		close(socketfd);
		return -1;
	}
	return socketfd;
}
/*void refreshClient(){
	char inputBuf[256];
	initUI();
	while(1){
		inputText(inputBuf);
		usleep(50000);
	}
}*/
int starter(int socketfd){
	//char msg[256];
	char cmd[10];
	printf("[0]: Login\n");
	printf("[1]: Sign in\n");
	int key;
	scanf(" %d", &key);
	if(key == 0){
		sendCmd(socketfd, "USRLOGIN");
		char userId[20];
		char passWd[20];
		printf("USER ID: ");
		scanf(" %16s", userId);
		printf("PASSWORD: ");
		scanf(" %16s", passWd);
		//send ID and passwd to server
		sendMsg_UTF8(socketfd, userId);
		sendMsg_UTF8(socketfd, passWd);
		if(recvCmd(socketfd, cmd) > 0){ // if recv message from server successfully
			if(strcmp(cmd, "LOGGEDIN") == 0)
				return 1;
		}
		return -1;
	}else if(key == 1){
		sendCmd(socketfd, "SIGN_IN_");
		char userId[20];
		char userName[20];
		char passWd[20];
		char passWdChk[20];
		printf("Prefer USER ID: ");
		scanf("%16s", userId);
		printf("USERNAME: ");
		scanf("%16s", userName);
		while(1){
			printf("PASSWORD: ");
			scanf(" %16s", passWd);
			printf("Double check PASSWORD: ");
			scanf(" %16s", passWdChk);
			if(strcmp(passWd, passWdChk) == 0)
				break;
			else{
				printf("Try again? [y/n]:");
				char ch;
				scanf(" %c", &ch);
				if(ch == 'y')
					continue;
				else{
					return -1;
					//todo: shutdown
				}
			}
		}
		sendMsg_UTF8(socketfd, userId);
		sendMsg_UTF8(socketfd, userName);
		sendMsg_UTF8(socketfd, passWd);
		
		if(recvCmd(socketfd, cmd) > 0){

			if(strcmp(cmd, "SIGNEDIN") == 0){
				printf("signed in\n");
				return 1;
			}
		}
		return -1;
	}
	return -1;
}
int main(){
	setlocale(LC_ALL, "");
	
	//refreshClient();
	int socketfd = connectToServer(SERVER_IP, SERVER_PORT);
	if(starter(socketfd) != 1) return 0;
	UI* myui = initUI();
	
	ThreadArgs* threadArgs = (ThreadArgs*)malloc(sizeof(ThreadArgs));
	threadArgs->myui = myui;
	threadArgs->socketfd = socketfd;
	pthread_t recvThreadId;
	pthread_create(&recvThreadId, NULL, recvThread, (void*)threadArgs);
	pthread_t sendThreadId;
	pthread_create(&sendThreadId, NULL, sendThread, (void*)threadArgs);
	handleUI(myui);
	//int msgLen;
	/*while(1){
		wint_t msg[300];
		msgLen = inputText(myui, msg);
		if(msgLen > 0){
			sendMessage(socketfd, msg);
		}
		usleep(10000);
	}*/
	destroyUI(myui);
	return 0;
}