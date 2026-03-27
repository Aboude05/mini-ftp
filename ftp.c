#include "ftp.h"
// void get_handler(int connfd){

// }

void handle_client_get(int connfd){
    request_t req;
    response_t res;
    int fd;

    if (Rio_readn(connfd, &req, sizeof(req)) != sizeof(request_t)) return;
    printf("CMD: %d | FILE: %s\n", req.type, req.filename);
    // Pour l'instant on gère que GET, si ce n'est pas GET on envoie une réponse d'erreur
    if(req.type != GET){
        res.status = 1;
        res.taille = 0;
        Rio_writen(connfd, &res, sizeof(res));
        return;
    }
    char path[512];
    sprintf(path, "%s/%s", SERVER_ROOT, req.filename); // server_files/filename
    fd = open(path, O_RDONLY, 0);
    if (fd < 0) {
        res.status = 1;
        res.taille = 0;
        Rio_writen(connfd, &res, sizeof(res));
        return;
    }
    struct stat st;
    fstat(fd, &st);

    size_t size = st.st_size;
    char *buffer = malloc(size);
    if (buffer == NULL) {
        close(fd);
        res.status = 1;
        res.taille = 0;
        Rio_writen(connfd, &res, sizeof(res));
        return;
    }

    if (read(fd, buffer, size) != size) {
        free(buffer);
        close(fd);
        res.status = 1;
        res.taille = 0;
        Rio_writen(connfd, &res, sizeof(res));
        return;
    }

    res.status = 0;
    res.taille = size;
    Rio_writen(connfd, &res, sizeof(res));
    Rio_writen(connfd, buffer, size);

    free(buffer);
    close(fd);

}

void handle_client_multiple_commands(int connfd){
    rio_t rio;
    request_t req;
    response_t res;
    int fd;
    Rio_readinitb(&rio, connfd);
    while(1){
        if (Rio_readn(connfd, &req, sizeof(req)) != sizeof(request_t)) return;
        printf("CMD: %d | FILE: %s\n", req.type, req.filename);
        // Pour l'instant on gère que GET, si ce n'est pas GET on envoie une réponse d'erreur
        if(req.type != GET){
            res.status = 1;
            res.taille = 0;
            Rio_writen(connfd, &res, sizeof(res));
            return;
        }
        char path[512];
        sprintf(path, "%s/%s", SERVER_ROOT, req.filename); // server_files/filename
        fd = open(path, O_RDONLY, 0);
        if (fd < 0) {
            res.status = 1;
            res.taille = 0;
            Rio_writen(connfd, &res, sizeof(res));
            return;
        }
        struct stat st;
        fstat(fd, &st);

        size_t size = st.st_size;
        res.taille = size;
        res.status = 0;
        Rio_writen(connfd, &res, sizeof(res));
        
        char *buffer = malloc(MAXBUF);

        if (buffer == NULL) {
            close(fd);
            res.status = 1;
            res.taille = 0;
            Rio_writen(connfd, &res, sizeof(res));
            return;
        }

        //Rio_writen(connfd, buffer, strlen(buffer)); //Rio_writen(connfd, "OK\n", 3);

        while ((res.taille = read(fd, buffer, MAXBUF)) > 0) {
            res.status = 0;
            
            Rio_writen(connfd, buffer, res.taille);
            Rio_writen(connfd, &res, sizeof(res));
            Rio_readn(connfd, &res, sizeof(res));
            if(res.status != 0){
                free(buffer);
                close(fd);
                break;
            }

        }

        close(fd);
    }


}


// void traitement(connfd){

// }

















// void file_transfer_stat(int connfd){
//     char filename[MAXLINE];
//     char line[MAXLINE];
//     char cmd[MAXLINE];
//     rio_t rio;
//     int fd;

//     Rio_readinitb(&rio, connfd); 
//     if (Rio_readlineb(&rio, line, MAXLINE) <= 0) return;
//     line[strcspn(line, "\n")] = '\0'; 
//     sscanf(line, "%s %s", cmd, filename);
//     if (strcmp(cmd, "GET") != 0) {
//         Rio_writen(connfd, "ERROR\n", 6);
//         return;
//     }

//     printf("CMD: %s | FILE: %s\n", cmd, filename);
//     char path[512];
//     sprintf(path, "server_files/%s", filename); 
//     fd = open(path, O_RDONLY, 0);
//     if (fd < 0) {
//         Rio_writen(connfd, "ERROR\n", 6);
//         return;
//     }
//     Rio_writen(connfd, "OK\n", 3);

//     struct stat st;
//     fstat(fd, &st);
//     size_t size = st.st_size;
//     char *buffer = malloc(size);
//     read(fd,buffer,size);
//     Rio_writen(connfd,buffer,size);
//     free(buffer);
// }

// void traitement(int connfd){
//     char filename[MAXLINE];
//     char line[MAXLINE];
//     char cmd[MAXLINE];
//     char buf[MAXLINE];
//     rio_t rio;
//     int fd;
//     ssize_t n;
//     Rio_readinitb(&rio, connfd); // lire nom de fichier 
//     // if (Rio_readlineb(&rio, line, MAXLINE) <= 0) return;
//     // enlever le \n
//     while(Rio_readlineb(&rio, line, MAXLINE) > 0){   
//         line[strcspn(line, "\n")] = '\0'; // quand on open "file.txt" ≠ "file.txt\n"
//         sscanf(line, "%s %s", cmd, filename);
//         if (strcmp(cmd, "GET") != 0) {
//             Rio_writen(connfd, "ERROR\n", 6);
//             return;
//         }

//         printf("CMD: %s | FILE: %s\n", cmd, filename);
//         char path[512];
//         sprintf(path, "server_files/%s", filename); //server_files/filename
//         fd = open(path, O_RDONLY, 0);
//         if (fd < 0) {
//             Rio_writen(connfd, "ERROR\n", 6);
//             return;
//         }
//         Rio_writen(connfd, "OK\n", 3);

//         while ((n = read(fd, buf, MAXLINE)) > 0) {
//             Rio_writen(connfd, buf, n);
//         }
//         Rio_writen(connfd, "OK\n", 3);
//         continue;
        
//     }
    

//     close(fd);
// }

// void file_transfer(int connfd) {
//     char filename[MAXLINE];
//     char line[MAXLINE];
//     char cmd[MAXLINE];
//     char buf[MAXLINE];
//     rio_t rio;
//     int fd;
//     ssize_t n;

//     Rio_readinitb(&rio, connfd); // lire nom de fichier 
//     if (Rio_readlineb(&rio, line, MAXLINE) <= 0) return;
//     // enlever le \n
//     line[strcspn(line, "\n")] = '\0'; // quand on open "file.txt" ≠ "file.txt\n"
//     sscanf(line, "%s %s", cmd, filename);
//     if (strcmp(cmd, "GET") != 0) {
//         Rio_writen(connfd, "ERROR\n", 6);
//         return;
//     }

//     printf("CMD: %s | FILE: %s\n", cmd, filename);
//     char path[512];
//     sprintf(path, "server_files/%s", filename); //server_files/filename
//     fd = open(path, O_RDONLY, 0);
//     if (fd < 0) {
//         Rio_writen(connfd, "ERROR\n", 6);
//         return;
//     }
//     Rio_writen(connfd, "OK\n", 3);

//     while ((n = read(fd, buf, MAXLINE)) > 0) {
//         Rio_writen(connfd, buf, n);
//     }
    

//     close(fd);
// }