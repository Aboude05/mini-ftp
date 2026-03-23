#ifndef _FILECLIENT_H_
#define _FILECLIENT_H_
#define MAX_NAME_LEN 256
#define NPROC 5
#define PORT 2121

typedef enum typereq{
    GET,
    PUT,
    LS
}typereq_t;

typedef struct request{
    typereq_t type;
    char file[MAX_NAME_LEN];
}request_t;

typedef struct {
    int status;   // 0 = OK, 1 = ERROR
} response_t;

#endif