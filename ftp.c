#include "ftp.h"


void handle_client_get_once_one_block(int connfd){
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
        if (Rio_readn(connfd, &req, sizeof(req)) != sizeof(request_t)) break;
        printf("CMD: %d | FILE: %s\n", req.type, req.filename);
        fflush(stdout);
        // Pour l'instant on gère que GET, si ce n'est pas GET on envoie une réponse d'erreur
        if(req.type != GET){
            res.status = 1;
            res.taille = 0;
            Rio_writen(connfd, &res, sizeof(res));
            continue;
        }
        char path[512];
        sprintf(path, "%s/%s", SERVER_ROOT, req.filename); // server_files/filename
        fd = open(path, O_RDONLY, 0);
        if (fd < 0) {
            res.status = 1;
            res.taille = 0;
            Rio_writen(connfd, &res, sizeof(res));
            continue;
        }
        struct stat st;
        if (fstat(fd, &st) < 0) {
            close(fd);
            res.status = 1;
            res.taille = 0;
            Rio_writen(connfd, &res, sizeof(res));
            continue;
        }

        size_t size = st.st_size;
        if (req.offset > 0 && req.offset < (long)size) {
            lseek(fd, req.offset, SEEK_SET);
            printf("Resuming from byte %ld\n", req.offset);
        }
        res.taille = size;
        res.status = 0;
        Rio_writen(connfd, &res, sizeof(res));
        
        char buffer[MAXBUF];
        ssize_t n;
        while ((n = read(fd, buffer, MAXBUF)) > 0) {
            Rio_writen(connfd, buffer, n);
            res.status = 0;
            response_t ack;
            Rio_readn(connfd, &ack, sizeof(ack));
            if (ack.status!=0) break;
        }

        close(fd);
    }


}

// returns bytes already received, or 0 if no progress file exists
long check_progress(const char *filename) {
    char progress_path[512];
    sprintf(progress_path, "%s/%s%s", CLIENT_ROOT, filename, PROGRESS_EXT);
    FILE *f = fopen(progress_path, "r");
    if (f == NULL) return 0;  // no progress file, recommencer de nouveuax
    progress_t p;
    fread(&p, sizeof(progress_t), 1, f);
    fclose(f);
    printf("Resuming download of %s from byte %ld\n", filename, p.bytes_received);
    return p.bytes_received;
}

void save_progress(const char *filename, long received, long total) {
    char progress_path[512];
    sprintf(progress_path, "%s/%s%s", CLIENT_ROOT, filename, PROGRESS_EXT);
    FILE *f = fopen(progress_path, "w");
    if (f == NULL) return;
    progress_t p;
    strcpy(p.filename, filename);
    p.bytes_received = received;
    p.total_size = total;
    fwrite(&p, sizeof(progress_t), 1, f);
    fclose(f);
}

void delete_progress(const char *filename) {
    int fd = open(filename, O_RDONLY | O_TRUNC, 0);
    if (fd >= 0) {
        close(fd);
        exit(0);
    }
    exit(1);
    
}


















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