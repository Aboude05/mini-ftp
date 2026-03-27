/*
 * fileserveur.c - file transfer server
 */

#include "csapp.h"
#include <stdio.h>
#include "ftp.h"


pid_t parent_pid;

void sigint_handler(int sig) {
    if (getpid() == parent_pid) {
        printf("\nShutting down server...\n");
        kill(0, SIGINT);
    }
    exit(0);
}

int main(int argc, char **argv)
{
    int listenfd, connfd, port;
    socklen_t clientlen;
    struct sockaddr_in clientaddr;
    char client_ip_string[INET_ADDRSTRLEN];
    char client_hostname[MAX_NAME_LEN];

    port = PORT;

    listenfd = Open_listenfd(port);
    parent_pid = getpid();
    Signal(SIGINT, sigint_handler);

    for (int i = 0; i < NB_PROC; i++) {
        if (Fork() == 0) {  
            while (1) {
                clientlen = sizeof(clientaddr);
                connfd = Accept(listenfd, (SA *)&clientaddr, &clientlen);

                /* affichage ports */
                struct sockaddr_in localaddr, peeraddr;
                socklen_t addrlen = sizeof(struct sockaddr_in);

                getsockname(connfd, (SA *)&localaddr, &addrlen);
                getpeername(connfd, (SA *)&peeraddr, &addrlen);

                printf("SERVER (worker %d):\n", getpid());
                printf("Server port: %d\n", ntohs(localaddr.sin_port));
                printf("Client port: %d\n", ntohs(peeraddr.sin_port));

                /* infos client */
                Getnameinfo((SA *)&clientaddr, clientlen,
                            client_hostname, MAX_NAME_LEN, 0, 0, 0);

                Inet_ntop(AF_INET, &clientaddr.sin_addr,
                          client_ip_string, INET_ADDRSTRLEN);

                printf("connected to %s (%s)\n",
                       client_hostname, client_ip_string);

                handle_client_get_once_one_block(connfd);

                Close(connfd);
                
            }
            exit(0);
        }
        
    }

    /* parent ne fait rien (ou pause) */
    while (1)
        pause();
}