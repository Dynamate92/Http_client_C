#include <stdlib.h>     /* exit, atoi, malloc, free */
#include <stdio.h>
#include <unistd.h>     /* read, write, close */
#include <string.h>     /* memcpy, memset, strncat */
#include <sys/socket.h> /* socket, connect */
#include <netinet/in.h> /* struct sockaddr_in, struct sockaddr */
#include <netdb.h>      /* struct hostent, gethostbyname */
#include <arpa/inet.h>
#include "helper.h"
#include "requests.h"

#define BUFLEN 4096
#define LINELEN 1000

char *compute_get_request(char *host, char *url, char *query_params,
                          char **cookies, int cookies_count, char *jwt_token)
{
    char *request = calloc(BUFLEN, sizeof(char));
    if (!request) error("calloc request");

    char line[LINELEN];

    // 1. prima linie: GET /url[?query] HTTP/1.1
    if (query_params != NULL) {
        snprintf(line, LINELEN, "GET %s?%s HTTP/1.1", url, query_params);
    } else {
        snprintf(line, LINELEN, "GET %s HTTP/1.1", url);
    }
    compute_message(request, line);

    // 2. Host header
    snprintf(line, LINELEN, "Host: %s", host);
    compute_message(request, line);

    // 3. Authorization header, dacă e prezent token-ul JWT
    if (jwt_token != NULL) {
        snprintf(line, LINELEN, "Authorization: Bearer %s", jwt_token);
        compute_message(request, line);
    }

    // 4. Cookie header, dacă avem cookie-uri
    if (cookies != NULL && cookies_count > 0) {
        strcpy(line, "Cookie: ");
        for (int i = 0; i < cookies_count; ++i) {
            strcat(line, cookies[i]);
            if (i < cookies_count - 1)
                strcat(line, "; ");
        }
        compute_message(request, line);
    }

    // 5. Linie goală care semnalează sfârșitul headerelor
    strcat(request, "\r\n");

    return request;
}

char *compute_post_request(char *host, char *url, char *content_type,
                           char **body_data, int body_data_fields_count,
                           char **cookies, int cookies_count, char *jwt_token)
{
    char *request = calloc(BUFLEN, sizeof(char));
    if (!request) error("calloc request");

    char line[LINELEN], body[BUFLEN] = {0};

    // 1. prima linie: POST /url HTTP/1.1
    snprintf(line, LINELEN, "POST %s HTTP/1.1", url);
    compute_message(request, line);

    // 2. Host
    snprintf(line, LINELEN, "Host: %s", host);
    compute_message(request, line);

    if (jwt_token) {
    snprintf(line, LINELEN, "Authorization: Bearer %s", jwt_token);
    compute_message(request, line);
}

    // 3. Content-Type
    snprintf(line, LINELEN, "Content-Type: %s", content_type);
    compute_message(request, line);

    // 4. construim body-ul
    for (int i = 0; i < body_data_fields_count; i++) {
        strcat(body, body_data[i]);
    }

    // 5. Content-Length
    snprintf(line, LINELEN, "Content-Length: %lu", strlen(body));
    compute_message(request, line);


    // 6. Cookie
    if (cookies != NULL && cookies_count > 0) {
        strcpy(line, "Cookie: ");
        for (int i = 0; i < cookies_count; ++i) {
            strcat(line, cookies[i]);
            if (i < cookies_count - 1)
                strcat(line, "; ");
        }
        compute_message(request, line);
    }

    // 7. linie goală (încheiere header)
    strcat(request, "\r\n");

    // 8. adăugăm body
    strcat(request, body);

    return request;
}

char *compute_put_request(char *host, char *url, char *content_type,
                          char **body_data, int body_data_fields_count,
                          char **cookies, int cookies_count, char *jwt_token)
{
    char *request = calloc(BUFLEN, sizeof(char));
    if (!request) error("calloc request");

    char line[LINELEN], body[BUFLEN] = {0};

    // 1. prima linie: PUT /url HTTP/1.1
    snprintf(line, LINELEN, "PUT %s HTTP/1.1", url);
    compute_message(request, line);

    // 2. Host
    snprintf(line, LINELEN, "Host: %s", host);
    compute_message(request, line);

    if (jwt_token) {
    snprintf(line, LINELEN, "Authorization: Bearer %s", jwt_token);
    compute_message(request, line);
}

    // 3. Content-Type
    snprintf(line, LINELEN, "Content-Type: %s", content_type);
    compute_message(request, line);

    // 4. construim body-ul
    for (int i = 0; i < body_data_fields_count; i++) {
        strcat(body, body_data[i]);
    }

    // 5. Content-Length
    snprintf(line, LINELEN, "Content-Length: %lu", strlen(body));
    compute_message(request, line);

    // 6. Cookie
    if (cookies != NULL && cookies_count > 0) {
        strcpy(line, "Cookie: ");
        for (int i = 0; i < cookies_count; ++i) {
            strcat(line, cookies[i]);
            if (i < cookies_count - 1)
                strcat(line, "; ");
        }
        compute_message(request, line);
    }

    // 7. linie goală (încheiere header)
    strcat(request, "\r\n");

    // 8. adăugăm body
    strcat(request, body);

    return request;
}

char *compute_delete_request(char *host, char *url, char *query_params,
                             char **cookies, int cookies_count, char *jwt_token)
{
    char *request = calloc(BUFLEN, sizeof(char));
    if (!request) error("calloc request");

    char line[LINELEN];

    // 1. prima linie: DELETE /url[?query] HTTP/1.1
    if (query_params != NULL) {
        snprintf(line, LINELEN, "DELETE %s?%s HTTP/1.1", url, query_params);
    } else {
        snprintf(line, LINELEN, "DELETE %s HTTP/1.1", url);
    }
    compute_message(request, line);

    // 2. Host
    snprintf(line, LINELEN, "Host: %s", host);
    compute_message(request, line);

    if (jwt_token) {
    snprintf(line, LINELEN, "Authorization: Bearer %s", jwt_token);
    compute_message(request, line);
}

    // 3. Cookie (dacă există)
    if (cookies != NULL && cookies_count > 0) {
        strcpy(line, "Cookie: ");
        for (int i = 0; i < cookies_count; ++i) {
            strcat(line, cookies[i]);
            if (i < cookies_count - 1)
                strcat(line, "; ");
        }
        compute_message(request, line);
    }

    // 4. încheiere header
    strcat(request, "\r\n");

    return request;
}
