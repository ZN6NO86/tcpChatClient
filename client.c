#include <curses.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <sys/socket.h>
#include <stdatomic.h>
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
#define SERVER_IP "198.13.50.125"
int cliSocket;
static atomic_bool isRunning = true;
//pthread_mutex_t msgQueueLock = PTHREAD_MUTEX_INITIALIZER;
//RINGBUF* msgQueue;

typedef struct TheadArgs{
	UI* myui;
	int socketfd;
}ThreadArgs;
typedef struct frame{
    char type[5];
    int len;
    char* text;
}Frame;

void sendMessage(int socketfd, wint_t* msg){
	char msgBuf[1024];
	wcstombs(msgBuf, msg, sizeof(msgBuf));
	int msgLen = strlen(msgBuf);
	if(msgLen == 0) return;
	char msgLenStr[5];
	/*(int i=3; i>=0; i--){
		cnt++;
		msgLenStr[i] = (tmp % 10)+48;
		tmp /= 10;
		if(tmp == 0) break;
	}
	if(cnt != 4){
		for(int i = 0; i < cnt; i++){
			msgLenStr[i] = msgLenStr[i+(4-cnt)];
			msgLenStr[i+(4-cnt)] = 0;
		}
	}
	for(int i = cnt; i < 4; i++)
		msgLenStr[i] = '*';*/
	msgLenStr[0] = '0' + (msgLen/1000) % 10;
	msgLenStr[1] = '0' + (msgLen/100) % 10;
	msgLenStr[2] = '0' + (msgLen/10) % 10;
	msgLenStr[3] = '0' + (msgLen % 10);
	msgLenStr[4] = '\0';
	char* frame = (char*)malloc(sizeof(char)*(msgLen+10));
	memcpy(frame, "TEXT", 4);
	memcpy(frame+4, msgLenStr, 4);
	memcpy(frame+8, msgBuf, msgLen);
	
	send(socketfd, frame, msgLen+8, 0);
	free(frame);
	//send(socketfd, msgBuf, msgLen, 0);
}
void sendMsg_UTF8(int socketfd, char* type, char* msg){
	int msgLen = strlen(msg);

	char msgLenStr[5];

	/*(int i=3; i>=0; i--){
		cnt++;
		msgLenStr[i] = (tmp % 10)+48;
		tmp /= 10;
		if(tmp == 0) break;
	}
	if(cnt != 4){
		for(int i = 0; i < cnt; i++){
			msgLenStr[i] = msgLenStr[i+(4-cnt)];
			msgLenStr[i+(4-cnt)] = 0;
		}
	}
	for(int i = cnt; i < 4; i++)
		msgLenStr[i] = '*';*/
	msgLenStr[0] = '0' + (msgLen/1000) % 10;
	msgLenStr[1] = '0' + (msgLen/100) % 10;
	msgLenStr[2] = '0' + (msgLen/10) % 10;
	msgLenStr[3] = '0' + (msgLen % 10);
	msgLenStr[4] = '\0';
	char* frame = (char*)malloc(sizeof(char)*(msgLen+10));
	memcpy(frame, type, 4);
	memcpy(frame+4, msgLenStr, 4);
	memcpy(frame+8, msg, msgLen);
	//printf("%s\n", frame);
	send(socketfd, frame, msgLen+8, 0);
	free(frame);
}
/*void sendCmd(int socketfd, char* cmd){
	send(socketfd, cmd, 8, 0);
}*/
int recvLine(int socketfd, Frame* msg/*char** msg*/){
   // char typeCh[5];	
	char head[8];
    long len = recv(socketfd, head, 8, MSG_WAITALL);
    if(len > 0){
	    memcpy(msg->type, head, 4);
	    msg->type[4] = '\0';

	    int msgLen = 0;
	    for(int i = 0; i < 4; i++){
	        if(head[i+4] < '0' || head[i+4] > '9') return -1;
	        msgLen = msgLen * 10 + (head[i+4] - '0');
	    }
	    msg->len = msgLen;
	    msg->text = (char*)malloc(sizeof(char)*(msgLen+5));
	    len = recv(socketfd, msg->text, msg->len, MSG_WAITALL);
	    if(len <= 0) return -1;
	    msg->text[msgLen] = '\0';
	    return msgLen;
    }else if(len == 0){
    	return 0;
    }else{
    	return -1;
    }
    
}
void *sendThread(void* args){
	ThreadArgs* sendArgs = (ThreadArgs*) args;
	while(1){

		if(queueIsEmpty(sendArgs->myui->sendQueue) == 1)
			continue;
		wchar_t* msg = queuePop(sendArgs->myui->sendQueue);
		if(wcscmp(msg, L"/quit") == 0){
			sendMsg_UTF8(sendArgs->socketfd, "UCMD", "/quit");
			free(msg);
			shutdown(sendArgs->socketfd, SHUT_RDWR);
			//destroyUI(sendArgs->myui);
			//exit(0);
			atomic_store(&isRunning, false);
			break;
		}else{
			sendMessage(sendArgs->socketfd, msg);
			free(msg);
		}
	}
	return NULL;
}
void *recvThread(void* args){
	ThreadArgs* recvArgs = (ThreadArgs*)args;
	//char *msg;
	Frame msg;
	while(1){
		int msgLen = recvLine(recvArgs->socketfd, &msg);
		if(msgLen > 0){
			wchar_t* wMsg = (wchar_t*)malloc(sizeof(wchar_t)*(msg.len+1));
			mbstowcs(wMsg, msg.text, msgLen+1);
			queuePush(recvArgs->myui->recvQueue, wMsg); 
			free(msg.text);
			msg.text = NULL;
		}else if(msgLen <= 0){
			// connect shut down
			if(atomic_load(&isRunning) == false){
				atomic_store(&recvArgs->myui->running, false);
				break;
			}
			
		}		
	}
	return NULL;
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
	if(inet_pton(AF_INET, ip, &serverAddr.sin_addr) <= 0){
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
	//char cmd[10];
	printf("[0]: Login\n");
	printf("[1]: Sign in\n");
	int key;
	scanf(" %d", &key);
	Frame cmdFromServer;
	if(key == 0){
		sendMsg_UTF8(socketfd, "SCMD", "USRLOGIN");
		char userId[20];
		char passWd[20];
		printf("USER ID: ");
		scanf(" %16s", userId);
		printf("PASSWORD: ");
		scanf(" %16s", passWd);
		//send ID and passwd to server
		sendMsg_UTF8(socketfd, "TEXT", userId);
		sendMsg_UTF8(socketfd, "TEXT", passWd);
		if(recvLine(socketfd, &cmdFromServer) > 0){ // if recv message from server successfully
			if(strcmp(cmdFromServer.text, "LOGGEDIN") == 0){
                printf("Successfully Logged in!");
                return 1;
            }else if(strcmp(cmdFromServer.text, "NO_USER_") == 0){
                printf("Invalid USER ID\n");
                return -1;
            }else if(strcmp(cmdFromServer.text, "WRONG_PW") == 0){
                printf("Invalid PASSWORD\n");
                return -1;
            }
		}else {
		    return -1;
		}
	}else if(key == 1){
		sendMsg_UTF8(socketfd, "SCMD", "SIGN_UP_");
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
                    printf("Please choose [2] to quit.\n");
                    return -1;
				}
			}
		}
		sendMsg_UTF8(socketfd, "TEXT", userId);
		sendMsg_UTF8(socketfd, "TEXT", userName);
		sendMsg_UTF8(socketfd, "TEXT", passWd);
		
		if(recvLine(socketfd, &cmdFromServer) > 0){

			if(strcmp(cmdFromServer.text, "SIGNEDUP") == 0){
				printf("successfully signed up!\n");
                sleep(1);
				return -1;
			}else if(strcmp(cmdFromServer.text, "NUNIQ_ID") == 0){
                printf("The USERID has been used, please try again.\n");
                return -1;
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
	//if(starter(socketfd) != 1) return 0;
    while(1){
        if(starter(socketfd) == 1){
            sendMsg_UTF8(socketfd, "TEXT", "NEXTSTEP");
             //todo send sign to server to let it build connection.
             break;
        }else {
            sendMsg_UTF8(socketfd, "TEXT", "CONTINUE");
            continue;
        }
    }
	UI* myui = initUI();
	ThreadArgs* threadArgs = (ThreadArgs*)malloc(sizeof(ThreadArgs));
	threadArgs->myui = myui;
	threadArgs->socketfd = socketfd;
	pthread_t recvThreadId;
	pthread_create(&recvThreadId, NULL, recvThread, (void*)threadArgs);
	pthread_t sendThreadId;
	pthread_create(&sendThreadId, NULL, sendThread, (void*)threadArgs);
    sendMsg_UTF8(socketfd, "TEXT", "CONNECT_");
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
	//shutdown(socketfd, SHUT_RDWR);
	pthread_join(sendThreadId, NULL);
	pthread_join(recvThreadId, NULL);
	close(socketfd);
	destroyUI(myui);
	return 0;
}
