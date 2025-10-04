/* helper.c – utilitare sockets + parsare răspunsuri */

#define _POSIX_C_SOURCE 200809L     /* pentru strdup() */

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include "helper.h"
#include "buffer.h"
#include "parson.h"

/* -------------------------------------------------- */

void error(const char *msg)
{
    perror(msg);
    exit(EXIT_FAILURE);
}

void compute_message(char *message, const char *line)
{
    strcat(message, line);
    strcat(message, "\r\n");
}

/* -------------------------------------------------- */
/* conexiune TCP                                      */
int open_connection(char *host_ip, int portno, int ip_type,
                    int socket_type, int flag)
{
    int sockfd = socket(ip_type, socket_type, flag);
    if (sockfd < 0) error("socket");

    struct sockaddr_in serv_addr = {0};
    serv_addr.sin_family = ip_type;
    serv_addr.sin_port   = htons(portno);
    if (inet_pton(AF_INET, host_ip, &serv_addr.sin_addr) <= 0)
        error("inet_pton");

    if (connect(sockfd, (struct sockaddr *)&serv_addr,
                sizeof(serv_addr)) < 0)
        error("connect");

    return sockfd;
}

void close_connection(int sockfd)
{
    close(sockfd);
}

/* -------------------------------------------------- */
/* trimitere / primire                                */
void send_to_server(int sockfd, char *message)
{
    size_t total = strlen(message), sent = 0;

    while (sent < total) {
        ssize_t bytes = write(sockfd, message + sent, total - sent);
        if (bytes < 0)  error("write");
        if (bytes == 0) break;
        sent += bytes;
    }
}

#define HEADER_TERM       "\r\n\r\n"
#define HEADER_TERM_SIZE  (sizeof(HEADER_TERM) - 1)
#define CONTENT_LENGTH_K  "Content-Length: "
#define CONTENT_LENGTH_SZ (sizeof(CONTENT_LENGTH_K) - 1)

char *receive_from_server(int sockfd)
{
    char temp[BUFLEN];
    buffer buf = buffer_init();
    size_t header_end = 0, content_len = 0;

    /* citeşte până găseşti sfârşitul header-ului + Content-Length */
    for (;;) {
        ssize_t bytes = read(sockfd, temp, BUFLEN);
        if (bytes < 0)  error("read");
        if (bytes == 0) break;

        buffer_add(&buf, temp, (size_t)bytes);

        int pos = buffer_find(&buf, HEADER_TERM, HEADER_TERM_SIZE);
        if (pos >= 0) {
            header_end = pos + HEADER_TERM_SIZE;
            int cl_pos = buffer_find_insensitive(&buf,
                                CONTENT_LENGTH_K, CONTENT_LENGTH_SZ);
            if (cl_pos >= 0) {
                cl_pos += CONTENT_LENGTH_SZ;
                content_len = strtoul(buf.data + cl_pos, NULL, 10);
            }
            break;
        }
    }

    /* citeşte restul corpului */
    size_t total = header_end + content_len;
    while (buf.size < total) {
        ssize_t bytes = read(sockfd, temp, BUFLEN);
        if (bytes < 0)  error("read");
        if (bytes == 0) break;
        buffer_add(&buf, temp, (size_t)bytes);
    }

    buffer_add(&buf, "", 1);          /* terminator \0 */
    return buf.data;                  /* ownership la apelant */
}

// helper.c (înlocuiește implementarea veche)
char *basic_extract_json_response(char *str)
{
    char *ptr_arr = strchr(str, '[');  // găsește '['
    char *ptr_obj = strchr(str, '{');  // găsește '{'
    if (!ptr_arr && !ptr_obj) return NULL;
    if (!ptr_arr)        return ptr_obj;
    if (!ptr_obj)        return ptr_arr;
    // întoarce primul caracter de JSON (array sau object)
    return (ptr_arr < ptr_obj ? ptr_arr : ptr_obj);
}



/* extrage prima valoare Set-Cookie */
char *extract_cookie(const char *response)
{
    const char *key = "Set-Cookie:";
    const char *start = strstr(response, key);
    if (!start) return NULL;

    start += strlen(key);
    while (*start == ' ' || *start == '\t') start++;

    const char *end = strchr(start, ';');
    if (!end) end = strstr(start, "\r\n");
    if (!end) end = response + strlen(response);

    size_t len = (size_t)(end - start);
    char *cookie = malloc(len + 1);
    if (!cookie) return NULL;
    strncpy(cookie, start, len);
    cookie[len] = '\0';
    return cookie;
}

/* extrage \"token\" dintr-un JSON */
char *extract_token(const char *json_body)
{
    if (!json_body) return NULL;
    JSON_Value *val = json_parse_string(json_body);
    if (!val) return NULL;

    const char *tok = json_object_get_string(json_value_get_object(val),
                                             "token");
    char *out = tok ? strdup(tok) : NULL;
    json_value_free(val);
    return out;
}
