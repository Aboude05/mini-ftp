/*
 * fileclient.c - file transfer client
 */
#include "csapp.h"
#include "ftp.h"

int main(int argc, char **argv)
{
    int clientfd, port;
    char *host, buf[MAXLINE];
    rio_t rio;

    if (argc != 2) {
        fprintf(stderr, "usage: %s <host>\n", argv[0]);
        exit(0);
    }
    host = argv[1];
    port = PORT;

    /*
     * Note that the 'host' can be a name or an IP address.
     * If necessary, Open_clientfd will perform the name resolution
     * to obtain the IP address.
     */
    clientfd = Open_clientfd(host, port);

    struct sockaddr_in localaddr, peeraddr;
    socklen_t addrlen = sizeof(struct sockaddr_in);
    getsockname(clientfd, (SA *)&localaddr, &addrlen); // écupérer info locale 
    getpeername(clientfd, (SA *)&peeraddr, &addrlen); // récupérer info serveur
    printf("CLIENT:\n");
    printf("Local port: %d\n", ntohs(localaddr.sin_port));
    printf("Server port: %d\n", ntohs(peeraddr.sin_port));
    
    /*
     * At this stage, the connection is established between the client
     * and the server OS ... but it is possible that the server application
     * has not yet called "Accept" for this connection
     */
    printf("client connected to server OS\n"); 
    
    Rio_readinitb(&rio, clientfd);

    Fgets(buf, MAXLINE, stdin);
    Rio_writen(clientfd, buf, strlen(buf));

    while (Rio_readlineb(&rio, buf, MAXLINE) > 0) {
        Fputs(buf, stdout);
    }
    Close(clientfd);
    exit(0);
}
