#include "csapp.h"


#ifndef _FILECLIENT_H_
#define _FILECLIENT_H_
#define MAX_NAME_LEN 256
#define NB_PROC 5
#define PORT 2121
#define SERVER_ROOT "./server_files"
#define CLIENT_ROOT "./client_files"

typedef enum typereq{
    GET = 1,
    PUT = 2,
    LS = 3,
    bye = 4
}typereq_t;

typedef struct request{
    int type;
    char filename[MAX_NAME_LEN];
}request_t;

typedef struct {
    int status;   // 0 = OK, 1 = ERROR
    int taille; // taille de données à transférer

} response_t;

void handle_client_get_once_one_block(int connfd);
void handle_client_multiple_commands(int connfd);







#endif