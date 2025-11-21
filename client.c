/*******************************************************************************
 * Author      : Matthew Mohamed
 * Name        : client.c
 * Pledge      : I pledge my honor that I have abided by the Stevens Honor System.
 ******************************************************************************/
#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>   
#include <stdlib.h> 
#include <sys/select.h>

void parse_connect(int argc, char** argv, int* server_fd){

    int opt;
    char *ip_add = "127.0.0.1"; /*IP_address Default to "127.0.0.1";*/
    int port_number = 2555;

    while((opt = getopt(argc, argv, ":i:p:h")) != -1)  
    {  
        switch(opt)  
        {  
            case 'i':
                /*IP_address Default to "127.0.0.1";*/
                ip_add = optarg;
                break;
            case 'p':
                /*port_number Default to 25555;*/
                port_number = atoi(optarg);
                break;
            case 'h':
                /*Display this help info.*/
                printf("Usage: %s [-i IP_address] [-p port_number] [-h]\n", argv[0]);
                printf("  -i             IP_address Default to 127.0.0.1;\n");
                printf("  -p             port_number Default to 25555;\n");
                printf("  -h             display this help info;\n");
                exit(EXIT_FAILURE);
                break;
            case '?':
                fprintf(stderr, "Error: Unknown option '-<%c>' received.\n", optopt);
                exit(EXIT_FAILURE);
        }  
    }  




    int alien_fd;
    struct sockaddr_in tower_addr;
    socklen_t addr_size = sizeof(tower_addr);

    //Create TCP socket 
    alien_fd = socket(PF_INET, SOCK_STREAM, 0);

    memset(&tower_addr, 0, sizeof(tower_addr));
    tower_addr.sin_family      = AF_INET;
    tower_addr.sin_port        = htons(port_number);          
    tower_addr.sin_addr.s_addr = inet_addr(ip_add);

    //Connect 
    connect(alien_fd, (struct sockaddr *)&tower_addr, addr_size);

    *server_fd = alien_fd;

}


int main(int argc, char *argv[]){
    int server_fd;
    parse_connect(argc, argv, &server_fd);

    char buffer[2048];         
    int n = recv(server_fd, buffer, sizeof(buffer)-1, 0);

    if (n <= 0) {
        fprintf(stderr,"Server closed connection.\n");
        return 1;
    }
    buffer[n] = '\0';
    printf("[Game Master]: %s", buffer);
    fflush(stdout);

    //Send name
    printf("[You]: "); fflush(stdout);
    n = read(0, buffer, sizeof(buffer)-1);
    if (n <= 0) 
        return 0;
    buffer[n] = '\0';
    send(server_fd, buffer, strlen(buffer), 0);

    fd_set readset;
    int maxfd = server_fd;
    int have_question = 0;

    while (1) {
        FD_ZERO(&readset);
        FD_SET(server_fd, &readset);
        if (have_question) 
            FD_SET(0, &readset);

        if (select(maxfd+1, &readset, NULL, NULL, NULL) < 0) {
            perror("select"); 
            break;
        }

        if (FD_ISSET(server_fd, &readset)) {
            n = recv(server_fd, buffer, sizeof(buffer)-1, 0);
            if (n <= 0) {
                printf("Lost connection!\n");
                break;
            }
            buffer[n] = '\0';
            printf("[Server]: %s", buffer);
            fflush(stdout);

            if (strncmp(buffer, "Question", 8) == 0) {
                have_question = 1;
            }
        }

        if (have_question && FD_ISSET(0, &readset)) {
            n = read(0, buffer, sizeof(buffer)-1);
            if (n <= 0)
                break;
            buffer[n] = '\0';
            send(server_fd, buffer, strlen(buffer), 0);
            have_question = 0;
        }
    }

    close(server_fd);
    return 0;
}
