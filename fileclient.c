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

    while (1){
        Rio_readinitb(&rio, clientfd);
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
            char *buffer = malloc(res.taille);
            if(buffer == NULL){
                printf("Memory allocation error\n");
                exit(1); 
            }
            // if(Rio_readn(clientfd, buffer, res.taille) != res.taille){
            //     printf("Error reading file data\n");
            //     free(buffer);
            //     exit(1);
            // }
            gettimeofday(&end, NULL); // end timer
            double elapsed = (end.tv_sec - start.tv_sec) + (end.tv_usec - start.tv_usec) / 1e6;
            double kbps = (res.taille / 1024.0) / elapsed; //débit
            char path[512];
            sprintf(path, "%s/%s", CLIENT_ROOT, filename);
            int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if(fd < 0){
                perror("open error");
                free(buffer);
                exit(1);
            }
           
            long received = 0;
            while (received < res.taille) {
                long to_read;
                if (res.taille - received < MAXLINE) {
                    to_read = res.taille - received;
                } else {
                    to_read = MAXLINE;
                }
                n = Rio_readn(clientfd, buf, to_read);
                if (n <= 0)
                    break;
                write(fd, buf, n);
                res.status = 0; // envoyer un accusé de réception pour chaque bloc reçu
                Rio_writen(clientfd, &res, sizeof(res)); // envoyer un accusé de réception pour chaque bloc reçu
                received += n;
            }
            close(fd);
            free(buffer);
            printf("Transfer successfully complete.\n");
            printf("%d bytes received in %.3f seconds (%.2f Kbytes/s)\n", res.taille, elapsed, kbps);
        }
    }
    Close(clientfd);
    exit(0);
}


// Fgets(line, MAXLINE, stdin);
//     line[strcspn(line, "\n")] = '\0';
//     sscanf(line, "%s %s", cmd, filename);   // pour pouvoir parser le type de requete, saved line, puis enleve les saut a lign puis séparé cmd et filename
//     if(strcmp(cmd, "bye") == 0){
//         sprintf(buf, "bye\n");
//         Rio_writen(clientfd, buf, strlen(buf));
//         break;
//     }
//     if (strcmp(cmd, "GET") == 0) {
//         sprintf(buf, "GET %s\n", filename);
//         Rio_writen(clientfd, buf, strlen(buf));

//         Rio_readlineb(&rio, buf, MAX); // check réponse
//         if (strncmp(buf, "OK", 2) != 0) {
//             printf("Server error: %s\n", buf);
//             exit(1);
//         }
//         printf("Server response: %s", buf);
//         char path[512];
//         sprintf(path, "client_files/%s", filename);

//         int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
//         if (fd < 0) {
//             perror("open error");
//             exit(1);
//         }
        
//         while ((n = Rio_readnb(&rio, buf, MAXBUF)) > 0) {
//             write(fd,buf,n);
//         }
//         Close(fd);
//     }