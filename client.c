#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>

#include "client.h"
#include "helper.h"
#include "requests.h"
#include "parson.h"
#include "buffer.h"
#include <ctype.h>

#define HOST "63.32.125.183"
#define PORT 8081

/* variabile globale pentru sesiune */
char *session_cookie = NULL;
char *jwt_token      = NULL;

/* --------------------- helperi -------------------- */
static void read_line_trim(char *buf, size_t sz)
{
    if (fgets(buf, (int)sz, stdin) == NULL) {
        buf[0] = '\0';
        return;
    }
    buf[strcspn(buf, "\n")] = '\0';
}

/* --------------------- handler login_admin -------------------- */
void handle_login_admin(void)
{
    char username[100], password[100];

    printf("username=");
    read_line_trim(username, sizeof(username));

    printf("password=");
    read_line_trim(password, sizeof(password));

    /* -------- construire JSON payload -------- */
    JSON_Value  *root = json_value_init_object();
    JSON_Object *obj  = json_value_get_object(root);
    json_object_set_string(obj, "username", username);
    json_object_set_string(obj, "password", password);
    char *payload = json_serialize_to_string(root);

    /* -------- construire cerere HTTP --------- */
    char *body_vec[] = { payload };
    char *request = compute_post_request((char*)HOST,
                                         "/api/v1/tema/admin/login",
                                         "application/json",
                                         body_vec, 1,
                                         NULL, 0, NULL);

    /* -------- trimitere cerere --------------- */
    int sockfd = open_connection((char*)HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);
    close_connection(sockfd);
    
    int status = 0;
    sscanf(response, "HTTP/%*d.%*d %d", &status);

    if (status / 100 == 2) {
        char *cookie = extract_cookie(response);
        if (cookie) {
            free(session_cookie);
            session_cookie = cookie;
        }
        printf("SUCCESS: Admin autentificat cu succes\n");
    } else {
        printf("ERROR: Autentificare esuata\n");
    }

    /* -------- curăţare ------------------------ */
    json_free_serialized_string(payload);
    json_value_free(root);
    free(request);
    free(response);
}
void handle_add_user(void)
{
    if (!session_cookie) {
        printf("ERROR: Lipsa rol admin\n");
        return;
    }

    char username[100], password[100];
    printf("username=");
    read_line_trim(username, sizeof(username));
    printf("password=");
    read_line_trim(password, sizeof(password));

    /* JSON payload */
    JSON_Value  *root = json_value_init_object();
    JSON_Object *obj  = json_value_get_object(root);
    json_object_set_string(obj, "username", username);
    json_object_set_string(obj, "password", password);
    char *payload = json_serialize_to_string(root);

    /* vector body + cookie */
    char *body_vec[]   = { payload };
    char *cookie_vec[] = { session_cookie };

    char *request = compute_post_request(
                        (char*)HOST,
                        "/api/v1/tema/admin/users",
                        "application/json",
                        body_vec, 1,
                        cookie_vec, 1, jwt_token);

    int sockfd = open_connection((char*)HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);
    close_connection(sockfd);

    int status = 0;
    sscanf(response, "HTTP/%*d.%*d %d", &status);

    if (status / 100 == 2) {
        printf("SUCCESS: Utilizator adăugat cu succes\n");
    } else {
        printf("ERROR: Nu s-a putut adăuga utilizatorul\n");
    }

    /* cleanup */
    json_free_serialized_string(payload);
    json_value_free(root);
    free(request);
    free(response);
}

void handle_get_users(void)
{
    if (!session_cookie) {
        printf("ERROR: Lipsă rol admin\n");
        return;
    }

    /* construire cerere GET */
    char *cookie_vec[] = { session_cookie };
    char *request = compute_get_request(
                        HOST,
                        "/api/v1/tema/admin/users",
                        NULL,
                        cookie_vec, 1, jwt_token);

    int sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);
    close_connection(sockfd);

    /* extragem statusul HTTP */
    int status = 0;
    sscanf(response, "HTTP/%*d.%*d %d", &status);

    if (status / 100 != 2) {
        printf("ERROR: Nu s-au putut prelua utilizatorii\n");
    } else {
        char *json = basic_extract_json_response(response);
        JSON_Value  *root = json_parse_string(json);
        JSON_Object *obj  = json_value_get_object(root);
        JSON_Array  *arr  = json_object_get_array(obj, "users");

        printf("SUCCESS: Lista utilizatorilor\n");
        size_t n = json_array_get_count(arr);
        for (size_t i = 0; i < n; i++) {
            JSON_Object *u = json_array_get_object(arr, i);
            int          id   = (int)json_object_get_number(u, "id");
            const char  *user = json_object_get_string(u, "username");
            const char  *pass = json_object_get_string(u, "password");
            printf("#%d %s:%s\n", id, user, pass);
        }

        json_value_free(root);
    }

    free(request);
    free(response);
}

void handle_delete_user(void)
{
    if (!session_cookie) {
        printf("ERROR: Lipsă rol admin\n");
        return;
    }

    char username[100];
    printf("username=");
    read_line_trim(username, sizeof(username));

    /* URL cu parametru */
    char url[LINELEN];
    snprintf(url, LINELEN, "/api/v1/tema/admin/users/%s", username);

    /* construire cerere DELETE */
    char *cookie_vec[] = { session_cookie };
    char *request = compute_delete_request(
                        HOST,
                        url,
                        NULL,
                        cookie_vec, 1, jwt_token);

    int sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);
    close_connection(sockfd);

    /* status HTTP */
    int status = 0;
    sscanf(response, "HTTP/%*d.%*d %d", &status);
    if (status / 100 == 2) {
        printf("SUCCESS: Utilizator șters cu succes\n");
    } else {
        printf("ERROR: Nu s-a putut șterge utilizatorul\n");
    }

    free(request);
    free(response);
}


void handle_login(void)
{
    char admin_username[100], username[100], password[100];

    printf("admin_username=");
    read_line_trim(admin_username, sizeof(admin_username));

    printf("username=");
    read_line_trim(username, sizeof(username));

    printf("password=");
    read_line_trim(password, sizeof(password));

    /* JSON payload */
    JSON_Value  *root = json_value_init_object();
    JSON_Object *obj  = json_value_get_object(root);
    json_object_set_string(obj, "admin_username", admin_username);
    json_object_set_string(obj, "username", username);
    json_object_set_string(obj, "password", password);
    char *payload = json_serialize_to_string(root);

    /* construire cerere POST */
    char *body_vec[] = { payload };
    char *request = compute_post_request(
                        HOST,
                        "/api/v1/tema/user/login",
                        "application/json",
                        body_vec, 1,
                        NULL, 0, NULL);

    int sockfd   = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);
    close_connection(sockfd);

    /* status HTTP */
    int status = 0;
    sscanf(response, "HTTP/%*d.%*d %d", &status);
    if (status / 100 == 2) {
        char *cookie = extract_cookie(response);
        if (cookie) {
            free(session_cookie);
            session_cookie = cookie;
        }
        printf("SUCCESS: Autentificare reușită\n");
    } else {
        printf("ERROR: Autentificare eșuată\n");
    }

    /* cleanup */
    json_free_serialized_string(payload);
    json_value_free(root);
    free(request);
    free(response);
}

void handle_logout_admin(void)
{
    if (!session_cookie) {
        printf("ERROR: Neautentificat ca admin\n");
        return;
    }

    /* construire cerere GET /api/v1/tema/admin/logout cu cookie */
    char *cookie_vec[] = { session_cookie };
    char *request = compute_get_request(
                        HOST,
                        "/api/v1/tema/admin/logout",
                        NULL,
                        cookie_vec, 1, jwt_token);

    int sockfd   = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);
    close_connection(sockfd);

    /* status HTTP */
    int status = 0;
    sscanf(response, "HTTP/%*d.%*d %d", &status);
    if (status / 100 == 2) {
        printf("SUCCESS: Admin delogat\n");
        free(session_cookie);
        session_cookie = NULL;
    } else {
        printf("ERROR: Logout esuat\n");
    }

    free(request);
    free(response);
}

void handle_get_access(void)
{
    if (!session_cookie) {
        printf("ERROR: Este necesară autentificarea\n");
        return;
    }

    /* construire cerere GET /api/v1/tema/library/access cu cookie */
    char *cookie_vec[] = { session_cookie };
    char *request = compute_get_request(
                        HOST,
                        "/api/v1/tema/library/access",
                        NULL,
                        cookie_vec, 1, jwt_token);

    int sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);
    close_connection(sockfd);

    /* status HTTP */
    int status = 0;
    sscanf(response, "HTTP/%*d.%*d %d", &status);
    if (status / 100 == 2) {
        char *json = basic_extract_json_response(response);
        char *token = extract_token(json);
        if (token) {
            free(jwt_token);
            jwt_token = token;
            printf("SUCCESS: Token JWT primit\n");
        } else {
            printf("ERROR: Nu s-a găsit tokenul\n");
        }
    } else {
        printf("ERROR: Nu ai acces la librărie\n");
    }

    free(request);
    free(response);
}

void handle_logout(void)
{
    if (!session_cookie) {
        printf("ERROR: Neautentificat\n");
        return;
    }

    /* construire cerere GET /api/v1/tema/user/logout cu cookie */
    char *cookie_vec[] = { session_cookie };
    char *request = compute_get_request(
                        HOST,
                        "/api/v1/tema/user/logout",
                        NULL,
                        cookie_vec, 1, jwt_token);

    int sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);
    close_connection(sockfd);

    /* status HTTP */
    int status = 0;
    sscanf(response, "HTTP/%*d.%*d %d", &status);
    if (status / 100 == 2) {
        printf("SUCCESS: Utilizator delogat\n");
        free(session_cookie);
        session_cookie = NULL;
        free(jwt_token);
        jwt_token = NULL;
    } else {
        printf("ERROR: Logout eșuat\n");
    }

    free(request);
    free(response);
}

void handle_exit(void)
{
    free(session_cookie);
    free(jwt_token);
    exit(EXIT_SUCCESS);
}

void handle_add_movie(void)
{
    if (jwt_token == NULL) {
        printf("ERROR: Trebuie sa ai acces la library (foloseste get_access)\n");
        return;
    }

    //citire input
    char title[100], year[10], description[256], rating[100];
    printf("title=");     fflush(stdout); fgets(title, sizeof(title), stdin);
    printf("year=");      fflush(stdout); fgets(year, sizeof(year), stdin);
    printf("description=");fflush(stdout); fgets(description, sizeof(description), stdin);
    printf("rating=");    fflush(stdout); fgets(rating, sizeof(rating), stdin);

    //eliminare newline se putea si cu functia read_line_trim
    //dar am vrut sa arat cum se poate face
    title[strcspn(title, "\n")] = 0;
    year[strcspn(year, "\n")] = 0;
    description[strcspn(description, "\n")] = 0;
    rating[strcspn(rating, "\n")] = 0;

    //fac json
    char body[BUFLEN];
    snprintf(body, BUFLEN,
        "{"
        "\"title\":\"%s\","
        "\"year\":%d,"
        "\"description\":\"%s\","
        "\"rating\":%.1f"
        "}",
        title,
        atoi(year),
        description,
        atof(rating)
    );

    char *message = compute_post_request(
        HOST,
        "/api/v1/tema/library/movies",
        "application/json",
        (char *[]){ body }, 1,
        NULL, 0, jwt_token);

    int sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sockfd, message);
    char *response = receive_from_server(sockfd);
    close_connection(sockfd);

    char *json = basic_extract_json_response(response);
    JSON_Value  *rv   = json_parse_string(json);
    JSON_Object *robj = json_value_get_object(rv);
    const char *err = json_object_get_string(robj, "error");

    if (err) {
        printf("ERROR: %s\n", err);
    } else {
        printf("SUCCESS: Film adăugat\n");
    }

    json_value_free(rv);
    free(message);
    free(response);
}

void handle_get_movies(void)
{
    if (jwt_token == NULL) {
        printf("ERROR: Trebuie sa ai acces la library (foloseste get_access)\n");
        return;
    }

    char *request = calloc(BUFLEN, 1);
    char *line    = calloc(LINELEN, 1);

    sprintf(line, "GET /api/v1/tema/library/movies HTTP/1.1");
    compute_message(request, line);
    sprintf(line, "Host: %s", HOST);
    compute_message(request, line);
    sprintf(line, "Authorization: Bearer %s", jwt_token);
    compute_message(request, line);
    compute_message(request, "");

    int sockfd = open_connection((char*)HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);
    
    close_connection(sockfd);

    int status = 0;
    sscanf(response, "HTTP/%*d.%*d %d", &status);

    if (status / 100 == 2) {
        printf("SUCCESS: Lista filmelor\n");

        char *json_start = basic_extract_json_response(response);
        JSON_Value *val = json_parse_string(json_start);
        JSON_Object *obj = json_value_get_object(val);
        JSON_Array *arr = json_object_get_array(obj, "movies");

        for (size_t i = 0; i < json_array_get_count(arr); i++) {
            JSON_Object *movie = json_array_get_object(arr, i);
            int id = json_object_get_number(movie, "id");
            const char *title = json_object_get_string(movie, "title");
            printf("#%d %s\n", id, title);
        }

        json_value_free(val);
    } else {
        printf("ERROR: Cerere eșuată\n");
        printf("Răspuns server:\n%s\n", response);
    }

    free(request);
    free(line);
    free(response);
}

void handle_get_movie(void)
{
    char id[32];
    printf("id=");
    read_line_trim(id, sizeof(id));

    if (!jwt_token) {
        printf("ERROR: Fără acces library (folosește get_access)\n");
        return;
    }

    char url[128];
    snprintf(url, sizeof(url), "/api/v1/tema/library/movies/%s", id);

    char *request = calloc(BUFLEN, 1);
    char  line[LINELEN];

    sprintf(line, "GET %s HTTP/1.1", url);
    compute_message(request, line);

    sprintf(line, "Host: %s", HOST);
    compute_message(request, line);

    sprintf(line, "Authorization: Bearer %s", jwt_token);
    compute_message(request, line);

    if (session_cookie) {
        sprintf(line, "Cookie: %s", session_cookie);
        compute_message(request, line);
    }

    compute_message(request, "");

    int sock = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sock, request);
    char *response = receive_from_server(sock);
    close_connection(sock);

    free(request);

    //status pt verif
    int status = 0;
    sscanf(response, "HTTP/%*d.%*d %d", &status);

    if (status == 200) {
        char *json_str = basic_extract_json_response(response);
        JSON_Value  *val = json_parse_string(json_str);
        JSON_Object *obj = json_value_get_object(val);

        const char *title       = json_object_get_string(obj, "title");
        int         year        = (int)json_object_get_number(obj, "year");
        const char *description = json_object_get_string(obj, "description");
        const char * rating      = json_object_get_string(obj, "rating");

        printf("SUCCESS: Detalii film\n");
        printf("title: %s\n", title);
        printf("year: %d\n", year);
        printf("description: %s\n", description);
        printf("rating: %s\n", rating);

        json_value_free(val);
    } else {
        char *json_str = basic_extract_json_response(response);
        if (json_str) {
            JSON_Value  *val = json_parse_string(json_str);
            JSON_Object *obj = json_value_get_object(val);
            const char  *err = json_object_get_string(obj, "error");
            printf("ERROR: %s\n", err ? err : "Cerere eșuată");
            json_value_free(val);
        } else {
            printf("ERROR: Cerere eșuată\n");
        }
    }

    free(response);
}

void handle_update_movie(void)
{
    if (jwt_token == NULL) {
        printf("ERROR: Trebuie sa ai acces la library (foloseste get_access)\n");
        return;
    }

    char id[32], title[100], year[10], description[256], rating[100];
    printf("id=");
    read_line_trim(id, sizeof(id));
    printf("title=");
    read_line_trim(title, sizeof(title));
    printf("year=");
    read_line_trim(year, sizeof(year));
    printf("description=");
    read_line_trim(description, sizeof(description));
    printf("rating=");
    read_line_trim(rating, sizeof(rating));

    char body[BUFLEN];
    snprintf(body, BUFLEN,
        "{"
        "\"title\":\"%s\","
        "\"year\":%d,"
        "\"description\":\"%s\","
        "\"rating\":%.1f"
        "}",
        title,
        atoi(year),
        description,
        atof(rating)
    );

    char url[LINELEN];
    snprintf(url, LINELEN, "/api/v1/tema/library/movies/%s", id);

    char *message = compute_put_request(
        HOST,
        url,
        "application/json",
        (char *[]){ body }, 1,
        NULL, 0, jwt_token);

    int sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sockfd, message);
    char *response = receive_from_server(sockfd);
    
    close_connection(sockfd);

    int status = 0;
    sscanf(response, "HTTP/%*d.%*d %d", &status);

    if (status / 100 == 2) {
        printf("SUCCESS: Film actualizat\n");
    } else {
        printf("ERROR: Actualizare film eșuată\n");
        printf("Răspuns server:\n%s\n", response);
    }

    free(message);
}

void handle_delete_movie(void)
{
    if (jwt_token == NULL) {
        printf("ERROR: Trebuie să ai acces la library (folosește get_access)\n");
        return;
    }

    printf("id=");
    char id[40];
    read_line_trim(id, sizeof(id));

    char url[150];
    snprintf(url, sizeof(url), "/api/v1/tema/library/movies/%s", id);

    char *request = calloc(BUFLEN, 1);
    char *line    = calloc(LINELEN, 1);

    sprintf(line, "DELETE %s HTTP/1.1", url);
    compute_message(request, line);

    sprintf(line, "Host: %s", HOST);
    compute_message(request, line);

    sprintf(line, "Authorization: Bearer %s", jwt_token);
    compute_message(request, line);

    compute_message(request, "");

    int sockfd = open_connection((char *)HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);
    close_connection(sockfd);

    // status HTTP
    int status = 0;
    sscanf(response, "HTTP/%*d.%*d %d", &status);

    if (status / 100 == 2) {
        printf("SUCCESS: Film șters cu succes\n");
    } else {
        printf("ERROR: Nu s-a putut șterge filmul\n");
        printf("Răspuns server:\n%s\n", response);
    }

    // cleanup
    free(request);
    free(line);
    free(response);
}

void handle_get_collections(void)
{
    if (jwt_token == NULL) {
        printf("ERROR: Trebuie să ai acces la library (folosește get_access)\n");
        return;
    }

    char *request = calloc(BUFLEN, 1);
    char *line    = calloc(LINELEN, 1);

    sprintf(line, "GET /api/v1/tema/library/collections HTTP/1.1");
    compute_message(request, line);

    sprintf(line, "Host: %s", HOST);
    compute_message(request, line);

    sprintf(line, "Authorization: Bearer %s", jwt_token);
    compute_message(request, line);

    compute_message(request, "");

    int sockfd = open_connection((char *)HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);
    close_connection(sockfd);

    // status HTTP
    int status = 0;
    sscanf(response, "HTTP/%*d.%*d %d", &status);
    if (status / 100 != 2) {
        printf("ERROR: Cererea a eșuat\n");
        printf("Răspuns server:\n%s\n", response);
        free(request);
        free(line);
        free(response);
        return;
    }

    char *json_body = strstr(response, "\r\n\r\n");
    if (json_body) json_body += 4;

    JSON_Value  *val = json_parse_string(json_body);
    JSON_Object *obj = json_value_get_object(val);
    JSON_Array  *arr = json_object_get_array(obj, "collections");
    size_t n = json_array_get_count(arr);

    printf("SUCCESS: Lista colecțiilor\n");
    for (size_t i = 0; i < n; i++) {
        JSON_Object *collection = json_array_get_object(arr, i);
        int id = (int)json_object_get_number(collection, "id");
        const char *title = json_object_get_string(collection, "title");
        printf("#%d: Colectie %s\n", id, title);
    }

    // cleanup
    json_value_free(val);
    free(request);
    free(line);
    free(response);
}

void handle_add_collection(void)
{
    if (jwt_token == NULL) {
        printf("ERROR: Trebuie să ai acces la library (folosește get_access)\n");
        return;
    }

    char title[100];
    int num_movies;

    printf("title=");
    read_line_trim(title, sizeof(title));

    printf("num_movies=");
    scanf("%d", &num_movies);
    getchar();

    if (num_movies < 0) {
        printf("ERROR: num_movies invalid\n");
        return;
    }

    int sockfd = open_connection((char*)HOST, PORT, AF_INET, SOCK_STREAM, 0);

    JSON_Value *root = json_value_init_object();
    JSON_Object *obj = json_value_get_object(root);
    json_object_set_string(obj, "title", title);
    char *payload = json_serialize_to_string(root);

    char *request = compute_post_request(
        (char*)HOST,
        "/api/v1/tema/library/collections",
        "application/json",
        (char *[]){ payload }, 1,
        NULL, 0, jwt_token);

    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);

    char *json_body = strstr(response, "\r\n\r\n");
    if (json_body) json_body += 4;

    JSON_Value *resp_val = json_parse_string(json_body);
    JSON_Object *resp_obj = json_value_get_object(resp_val);
    const char *error = json_object_get_string(resp_obj, "error");

    if (error) {
        printf("ERROR: %s\n", error);
        goto cleanup;
    }

    int collection_id = (int)json_object_get_number(resp_obj, "id");
    printf("SUCCESS: Colecție adăugată cu ID %d\n", collection_id);

    for (int i = 0; i < num_movies; ++i) {
        printf("movie_id[%d]=", i);
        int movie_id;
        scanf("%d", &movie_id);
        getchar();

        // Construieste payload
        JSON_Value *movie_val = json_value_init_object();
        JSON_Object *movie_obj = json_value_get_object(movie_val);
        json_object_set_number(movie_obj, "id", movie_id);
        char *movie_payload = json_serialize_to_string(movie_val);

        char url[150];
        snprintf(url, sizeof(url), "/api/v1/tema/library/collections/%d/movies", collection_id);

        char *movie_request = compute_post_request(
            (char*)HOST,
            url,
            "application/json",
            (char *[]){ movie_payload }, 1,
            NULL, 0, jwt_token);

        send_to_server(sockfd, movie_request);
        char *movie_response = receive_from_server(sockfd);

        char *movie_body = strstr(movie_response, "\r\n\r\n");
        if (movie_body) movie_body += 4;

        JSON_Value *movie_resp_val = json_parse_string(movie_body);
        JSON_Object *movie_resp_obj = json_value_get_object(movie_resp_val);
        const char *movie_err = json_object_get_string(movie_resp_obj, "error");

        if (movie_err) {
            printf("ERROR la filmul %d: %s\n", i, movie_err);
        }

        // Cleanup per film
        json_free_serialized_string(movie_payload);
        json_value_free(movie_val);
        json_value_free(movie_resp_val);
        free(movie_request);
        free(movie_response);
    }

cleanup:
    json_free_serialized_string(payload);
    json_value_free(root);
    json_value_free(resp_val);
    free(request);
    free(response);
}

void handle_get_collection(void)
{
    if (jwt_token == NULL) {
        printf("ERROR: Trebuie să ai acces la library (folosește get_access)\n");
        return;
    }

    printf("id=");
    char id_str[40];
    read_line_trim(id_str, sizeof(id_str));

    int sockfd = open_connection((char*)HOST, PORT, AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        printf("ERROR: Nu s-a putut deschide conexiunea\n");
        return;
    }

    char url[140];
    snprintf(url, sizeof(url), "/api/v1/tema/library/collections/%s", id_str);

    char *request = calloc(BUFLEN, 1);
    char *line    = calloc(LINELEN, 1);

    sprintf(line, "GET %s HTTP/1.1", url);
    compute_message(request, line);

    sprintf(line, "Host: %s", HOST);
    compute_message(request, line);

    sprintf(line, "Authorization: Bearer %s", jwt_token);
    compute_message(request, line);

    compute_message(request, "");

    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);
    close_connection(sockfd);

    int status = 0;
    sscanf(response, "HTTP/%*d.%*d %d", &status);
    if (status == 404) {
        printf("ERROR: Colecția nu a fost găsită\n");
        goto cleanup;
    } else if (status / 100 != 2) {
        printf("ERROR: Cerere eșuată (cod %d)\n", status);
        goto cleanup;
    }

    char *body = basic_extract_json_response(response);
    JSON_Value  *val = json_parse_string(body);
    JSON_Object *obj = json_value_get_object(val);

    printf("SUCCESS: Detalii colecție\n");
    printf("title: %s\n", json_object_get_string(obj, "title"));
    printf("owner: %s\n", json_object_get_string(obj, "owner"));

    JSON_Array *movies = json_object_get_array(obj, "movies");
    size_t n = json_array_get_count(movies);
    for (size_t i = 0; i < n; i++) {
        JSON_Object *m = json_array_get_object(movies, i);
        int         mid   = (int)json_object_get_number(m, "id");
        const char *mtitle = json_object_get_string(m, "title");
        printf("#%d: %s\n", mid, mtitle);
    }

    json_value_free(val);

cleanup:
    free(request);
    free(line);
    free(response);
}

void handle_delete_collection(void)
{
    if (jwt_token == NULL) {
        printf("ERROR: Trebuie să ai acces la library (folosește get_access)\n");
        return;
    }

    printf("id=");
    char id_str[40];
    read_line_trim(id_str, sizeof(id_str));

    int sockfd = open_connection((char*)HOST, PORT, AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        printf("ERROR: Nu s-a putut deschide conexiunea\n");
        return;
    }

    char url[140];
    snprintf(url, sizeof(url), "/api/v1/tema/library/collections/%s", id_str);

    char *request = calloc(BUFLEN, 1);
    char *line    = calloc(LINELEN, 1);

    sprintf(line, "DELETE %s HTTP/1.1", url);
    compute_message(request, line);

    sprintf(line, "Host: %s", HOST);
    compute_message(request, line);

    sprintf(line, "Authorization: Bearer %s", jwt_token);
    compute_message(request, line);

    compute_message(request, "");

    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);
    close_connection(sockfd);

    int status = 0;
    sscanf(response, "HTTP/%*d.%*d %d", &status);

    if (status / 100 == 2) {
        printf("SUCCESS: Colecție ștearsă\n");
    } else {
        printf("ERROR: Nu s-a putut șterge colecția (cod %d)\n", status);
        printf("Răspuns server:\n%s\n", response);
    }

    // cleanup
    free(request);
    free(line);
    free(response);
}

void handle_add_movie_to_collection(void)
{
    if (jwt_token == NULL) {
        printf("ERROR: Trebuie să ai acces la library (folosește get_access)\n");
        return;
    }

    printf("collection_id=");
    char coll_id[40];
    read_line_trim(coll_id, sizeof(coll_id));

    printf("movie_id=");
    char movie_id[40];
    read_line_trim(movie_id, sizeof(movie_id));

    char url[180];
    snprintf(url, sizeof(url),
             "/api/v1/tema/library/collections/%s/movies", coll_id);

    JSON_Value  *root = json_value_init_object();
    JSON_Object *obj  = json_value_get_object(root);
    json_object_set_number(obj, "id", atoi(movie_id));
    char *payload = json_serialize_to_string(root);

    char *request = calloc(BUFLEN, 1);
    char *line    = calloc(LINELEN, 1);

    sprintf(line, "POST %s HTTP/1.1", url);
    compute_message(request, line);

    sprintf(line, "Host: %s", HOST);
    compute_message(request, line);

    sprintf(line, "Authorization: Bearer %s", jwt_token);
    compute_message(request, line);

    sprintf(line, "Content-Type: application/json");
    compute_message(request, line);

    sprintf(line, "Content-Length: %zu", strlen(payload));
    compute_message(request, line);

    compute_message(request, "");
    strncat(request, payload, BUFLEN - strlen(request) - 1);

    int sockfd = open_connection((char*)HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);
    close_connection(sockfd);

    // verificare status HTTP
    int status = 0;
    sscanf(response, "HTTP/%*d.%*d %d", &status);
    if (status / 100 == 2) {
        printf("SUCCESS: Film adăugat în colecție\n");
    } else {
        printf("ERROR: Nu s-a putut adăuga filmul în colecție (cod %d)\n", status);
    }

    // cleanup
    json_free_serialized_string(payload);
    json_value_free(root);
    free(request);
    free(line);
    free(response);
}

void handle_delete_movie_from_collection(void)
{
    if (jwt_token == NULL) {
        printf("ERROR: Trebuie să ai acces la library (folosește get_access)\n");
        return;
    }

    printf("collection_id=");
    char coll_id[40];
    read_line_trim(coll_id, sizeof(coll_id));

    printf("movie_id=");
    char movie_id[40];
    read_line_trim(movie_id, sizeof(movie_id));

    char url[200];
    snprintf(url, sizeof(url),
             "/api/v1/tema/library/collections/%s/movies/%s",
             coll_id, movie_id);

    char *request = calloc(BUFLEN, 1);
    char *line    = calloc(LINELEN, 1);

    sprintf(line, "DELETE %s HTTP/1.1", url);
    compute_message(request, line);

    sprintf(line, "Host: %s", HOST);
    compute_message(request, line);

    sprintf(line, "Authorization: Bearer %s", jwt_token);
    compute_message(request, line);

    compute_message(request, "");

    int sockfd = open_connection((char*)HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);
    close_connection(sockfd);

    int status = 0;
    sscanf(response, "HTTP/%*d.%*d %d", &status);

    if (status / 100 == 2) {
        printf("SUCCESS: Film șters din colecție\n");
    } else {
        printf("ERROR: Nu s-a putut șterge filmul din colecție (cod %d)\n", status);
    }

    // cleanup
    free(request);
    free(line);
    free(response);
}

void interpret_command(const char *cmd)
{
    if (strcmp(cmd, "login_admin") == 0) {
        handle_login_admin();
        return;
    }
    if (strcmp(cmd, "add_user") == 0) {
        handle_add_user();
        return;
    }
    if(strcmp(cmd, "delete_user") == 0) {
        handle_delete_user();
        return;
    }
    if (strcmp(cmd, "get_users") == 0) {
        handle_get_users();
        return;
    }
    if (strcmp(cmd, "login") == 0) {
        handle_login();
        return;
    }
    if (strcmp(cmd, "logout_admin") == 0) {
        handle_logout_admin();
        return;
    }
    if (strcmp(cmd, "get_access") == 0) {
        handle_get_access();
        return;
    }
    if(strcmp(cmd, "logout") == 0) {
        handle_logout();
        return;
    }
    if (strcmp(cmd, "exit") == 0) {
        handle_exit();
        return;
    }
    if (strcmp(cmd, "get_movies") == 0) {
        handle_get_movies();
        return;
    }
    if (strcmp(cmd, "add_movie") == 0) {
        handle_add_movie();
        return;
    }
    if (strcmp(cmd, "get_movie") == 0) {
        handle_get_movie();
        return;
    }
    if (strcmp(cmd, "update_movie") == 0) {
        handle_update_movie();
        return;
    }
    if (strcmp(cmd, "delete_movie") == 0) {
        handle_delete_movie();
        return;
    }
    if (strcmp(cmd, "get_collections") == 0) {
        handle_get_collections();
        return;
    }
    if (strcmp(cmd, "add_collection") == 0) {
        handle_add_collection();
        return;
    }
    if (strcmp(cmd, "get_collection") == 0) {
        handle_get_collection();
        return;
    }
    if (strcmp(cmd, "delete_collection") == 0) {
        handle_delete_collection();
        return;
    }
    if (strcmp(cmd, "add_movie_to_collection") == 0) {
        handle_add_movie_to_collection();
        return;
    }
    if (strcmp(cmd, "delete_movie_from_collection") == 0) {
        handle_delete_movie_from_collection();
        return;
    }

    printf("ERROR: Comanda necunoscuta\n");
}

int main(void)
{
    char cmd[64];

    while (1) {
        if (!fgets(cmd, sizeof(cmd), stdin))
            break;
        cmd[strcspn(cmd, "\n")] = '\0';

        if (strcmp(cmd, "exit") == 0)
            break;

        interpret_command(cmd);
    }

    free(session_cookie);
    free(jwt_token);

    return 0;
}
