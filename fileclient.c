/*
 * fileclient.c - file transfer client
 */
#include "csapp.h"
#include "ftp.h"

int main(int argc, char **argv)
{
    int clientfd, port;
    char *host, buf[MAXLINE];
    char filename[MAXLINE];
    char line[MAXLINE];
    char cmd[MAXLINE];
    rio_t rio;
    response_t res;
    request_t req;
    int n;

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
    getsockname(clientfd, (SA *)&localaddr, &addrlen); // récupérer info locale 
    getpeername(clientfd, (SA *)&peeraddr, &addrlen); // récupérer info serveur
    printf("CLIENT:\n");
    
    /*
     * At this stage, the connection is established between the client
     * and the server OS ... but it is possible that the server application
     * has not yet called "Accept" for this connection
     */
    printf("client connected to server OS\n"); 

    Rio_readinitb(&rio, clientfd);
    while (1){
        printf("ftp> ");
        fflush(stdout);
        if(fgets(line, MAXLINE, stdin) == NULL){
            printf("Error reading input\n");
            exit(1);
        }
        line[strcspn(line, "\n")] = '\0';
        sscanf(line, "%s %s", cmd, filename);
        if(strcmp(cmd, "bye") == 0){
            sprintf(buf, "bye\n");
            Rio_writen(clientfd, buf, strlen(buf));
            exit(1);
        }
        if(strcmp(cmd, "GET") == 0){
            req.type = GET;
            strcpy(req.filename, filename);

            long already_received = check_progress(filename);
            req.offset = already_received;

            struct timeval start, end;
            gettimeofday(&start, NULL);   // start timer
            Rio_writen(clientfd, &req, sizeof(req));
            if(Rio_readn(clientfd, &res, sizeof(res)) != sizeof(res)){
                printf("Error reading response\n");
                exit(1);
            }
            if(res.status != 0){
                printf("Server error\n");
                exit(1);
            }
            
            char path[512];
            sprintf(path, "%s/%s", CLIENT_ROOT, filename);
            int flags;
            if (already_received > 0){
                flags = O_WRONLY | O_APPEND;
            }
            else {
                flags = O_WRONLY | O_CREAT | O_TRUNC;
            }
            int fd = open(path, flags, 0644);
            if(fd < 0){
                perror("open error");
                exit(1);
            }
           
            long received = already_received;
            while (received < res.taille) {
                long to_read;
                if (res.taille - received < MAXLINE) {
                    to_read = res.taille - received;
                } else {
                    to_read = MAXLINE;
                }
                n = Rio_readn(clientfd, buf, to_read);
                if (n <= 0){
                    save_progress(filename, received, res.taille);
                    break;
                }
                write(fd, buf, n);
                save_progress(filename, received, res.taille);
                response_t ack;
                ack.status = 0;
                Rio_writen(clientfd, &ack, sizeof(ack)); // envoyer un accusé de réception pour chaque bloc reçu
                received += n;
            }
            gettimeofday(&end, NULL); // end timer
            double elapsed = (end.tv_sec - start.tv_sec) + (end.tv_usec - start.tv_usec) / 1e6;
            double kbps = (res.taille / 1024.0) / elapsed; //débit
            close(fd);
            printf("Transfer successfully complete.\n");
            printf("%d bytes received in %.3f seconds (%.2f Kbytes/s)\n", res.taille, elapsed, kbps);
        }
    }
    Close(clientfd);
    exit(0);
}
