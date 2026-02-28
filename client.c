#include <stdio.h>      /* printf, sprintf */
#include <stdlib.h>     /* exit, atoi, malloc, free */
#include <unistd.h>     /* read, write, close */
#include <string.h>     /* memcpy, memset */
#include <sys/socket.h> /* socket, connect */
#include <netinet/in.h> /* struct sockaddr_in, struct sockaddr */
#include <netdb.h>      /* struct hostent, gethostbyname */
#include <arpa/inet.h>
#include "helpers.h"
#include "requests.h"
#include "parson.h"

#define HOST "63.32.125.183"
#define PORT 8081

char *cookies[20];
char * session_cookie = NULL;

void free_session_cookie() {
    if (session_cookie != NULL) {
        free(session_cookie);
        session_cookie = NULL;
    }
}   

void store_cookie_from_response(char *response) {
    char *cookie_start = strstr(response, "Set-Cookie:");
    if (cookie_start) {
        cookie_start += strlen("Set-Cookie:");
        while (*cookie_start == ' ') cookie_start++;
        char *cookie_end = strchr(cookie_start, ';');
        if (cookie_end) {
            size_t len = cookie_end - cookie_start;
            free_session_cookie();
            session_cookie = calloc(len + 1, sizeof(char));
            strncpy(session_cookie, cookie_start, len);
            session_cookie[len] = 0;
            cookies[0] = session_cookie;
        }
        
        
    }

}

void login_admin() {
    char *username = malloc(100 * sizeof(char));
    char *password = malloc(100 * sizeof(char));
    printf("username=");
    fgets(username, 100, stdin);
    username[strcspn(username, "\n")] = 0;

    printf("password=");
    fgets(password, 100, stdin);
    password[strcspn(password, "\n")] = 0;

    JSON_Value *root_value = json_value_init_object();
    JSON_Object *root_object = json_value_get_object(root_value);
    json_object_set_string(root_object, "username", username);
    json_object_set_string(root_object, "password", password);

    char *serialized_string = json_serialize_to_string(root_value);
    char *body_data[] = { serialized_string };

    char *message = compute_post_request(HOST, "/api/v1/tema/admin/login", "application/json",
                                        body_data, 1, NULL, 0);

    int sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sockfd, message);
    free(message);
    free(username);
    free(password);

    char *response = receive_from_server(sockfd);
    store_cookie_from_response(response);
    close_connection(sockfd);

    if (strstr(response, "200 OK") != NULL) {
        printf("SUCCESS: Admin autentificat cu succes\n");
        store_cookie_from_response(response);
       
    } else {
         printf("ERROR: Autentificare eșuată\n");
    }

    free(response);
    json_free_serialized_string(serialized_string);
    json_value_free(root_value);
}

void add_user() {
    char *username = malloc(100 * sizeof(char));
    char *password = malloc(100 * sizeof(char));
    printf("username=");
    fgets(username, sizeof(username), stdin);
    username[strcspn(username, "\n")] = 0;

    printf("password=");
    fgets(password, sizeof(password), stdin);
    password[strcspn(password, "\n")] = 0;

    JSON_Value *root_value = json_value_init_object();
    JSON_Object *root_object = json_value_get_object(root_value);
    json_object_set_string(root_object, "username", username);
    json_object_set_string(root_object, "password", password);

    char *serialized_string = json_serialize_to_string(root_value);
    char *body_data[] = { serialized_string };
    
    char *message = compute_post_request(HOST, "/api/v1/tema/admin/users", "application/json",
                                        body_data, 1, cookies, 1);
    printf("%s\n", message);
    int sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sockfd, message);
    free(message);
    free(username);
    free(password);

    char *response = receive_from_server(sockfd);

    close_connection(sockfd);
    

    if (strstr(response, "200 OK") != NULL) {   
        printf("SUCCESS: Utilizator adaugat cu succes\n");
        store_cookie_from_response(response);
    } else {
        printf("ERROR: Adaugare de utilizator esuata\n");
        
    }

    free(response);
    json_free_serialized_string(serialized_string);
    json_value_free(root_value);
}


int main() {
    char command[100];
    while (1) {

        if (fgets(command, sizeof(command), stdin) == NULL) {
            break;
        }
        command[strcspn(command, "\n")] = 0;

        if (strcmp(command, "login_admin") == 0) {
            login_admin();
        }
        if (strcmp(command, "add_user") == 0) {
            add_user();
        }
         else if (strcmp(command, "exit") == 0) {
            break;
        }
    }

    free_session_cookie();
    return 0;
}
