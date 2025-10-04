/* client.h */
#ifndef CLIENT_H
#define CLIENT_H

/* variabile globale pentru sesiune */
extern char *session_cookie;   /* set-cookie primit la login_admin            */
extern char *jwt_token;        /* token jwt primit la get_access (enter_library) */

/* functie unica care decide ce handler apeleaza in functie de textul comenzii */
void interpret_command(const char *cmd);

/* ------------ handler-e ADMIN ------------ */
void handle_login_admin        (void);   /* login_admin                       */
void handle_add_user           (void);   /* add_user                          */
void handle_get_users          (void);   /* get_users                         */
void handle_delete_user        (void);   /* delete_user                       */
void handle_logout_admin       (void);   /* logout_admin                      */

/* ------------ handler-e USER ------------- */
void handle_login              (void);   /* login                             */
void handle_get_access         (void);   /* get_access                        */
void handle_logout             (void);   /* logout                            */

/* ------------ handler-e MOVIES ----------- */
void handle_get_movies         (void);   /* get_movies                        */
void handle_get_movie          (void);   /* get_movie                         */
void handle_add_movie          (void);   /* add_movie                         */
void handle_update_movie       (void);   /* update_movie                      */
void handle_delete_movie       (void);   /* delete_movie                      */

/* ------------ handler-e COLLECTIONS ------ */
void handle_get_collections               (void);   /* get_collections           */
void handle_get_collection                (void);   /* get_collection            */
void handle_add_collection                (void);   /* add_collection            */
void handle_delete_collection             (void);   /* delete_collection         */
void handle_add_movie_to_collection       (void);   /* add_movie_to_collection   */
void handle_delete_movie_from_collection  (void);   /* delete_movie_from_collection */

#endif /* CLIENT_H */
