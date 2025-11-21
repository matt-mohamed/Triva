/*******************************************************************************
 * Author      : Matthew Mohamed
 * Name        : server.c
 * Pledge      : I pledge my honor that I have abided by the Stevens Honor System.
 ******************************************************************************/
#include <unistd.h>   
#include <stdio.h>    
#include <stdlib.h> 
#include <sys/socket.h>
#include <netinet/in.h>
#include <string.h>
#include <arpa/inet.h> 
#include <sys/select.h>
#define MAX_CONNECTIONS 3

struct Player {
    int fd;
    int score;
    char name[128];
};

struct Entry {
    char prompt[1024];
    char options[3][50];
    int answer_idx;
};

int read_questions(struct Entry* arr, char* filename){
    FILE *fp = fopen(filename, "r");
    if (!fp) { 
        return -1; 
    }           

    char line[2048];   
    int  q = 0;

    while (q < 50 && fgets(line, sizeof line, fp)) {

        if (line[0] == '\n') 
            continue;

        //prompt
        line[strcspn(line, "\r\n")] = '\0';             
        strncpy(arr[q].prompt, line, 1024-1);
        arr[q].prompt[1024-1] = '\0';

        //options
        if (!fgets(line, sizeof line, fp)) 
            break;
        line[strcspn(line, "\r\n")] = '\0';

        char *tok = strtok(line, " \t");
        for (int i = 0; i < 3; i++) {
            if (!tok) { 
                fprintf(stderr,"Bad option line (Q%d)\n",q+1);
                fclose(fp); 
                return -1;
            }
            strncpy(arr[q].options[i], tok, 50-1);
            arr[q].options[i][50-1] = '\0';
            tok = strtok(NULL, " \t");
        }

        //answer
        if (!fgets(line, sizeof line, fp)) 
            break;
        line[strcspn(line, "\r\n")] = '\0';

        arr[q].answer_idx = -1;
        for (int i = 0; i < 3; i++)
            if (strcmp(line, arr[q].options[i]) == 0) {
                arr[q].answer_idx = i;
                break;
            }
        if (arr[q].answer_idx == -1) {
            fprintf(stderr,"Answer not found in options (Q%d)\n",q+1);
            fclose(fp); 
            return -1;
        }

        fgets(line, sizeof line, fp);  

        q++;
    }

    fclose(fp);
    return q;
}


int main(int argc, char *argv[]){
    int opt;
    char *question_file = "qshort.txt";  /*question_file Default to "qshort.txt";*/
    char *ip_add = "127.0.0.1"; /*IP_address Default to "127.0.0.1";*/
    int port_number = 2555;

    if(argc > 4){
        printf("Usage: %s [-f question_file] [-i IP_address] [-p port_number] [-h]\n", argv[0]);
        printf("  -f             question_file Default to qshort.txt;\n");
        printf("  -i             IP_address Default to 127.0.0.1;\n");
        printf("  -p             port_number Default to 25555;\n");
        printf("  -h             display this help info;\n");
        exit(EXIT_FAILURE);
    }

    while((opt = getopt(argc, argv, ":f:i:p:h")) != -1)  
    {  
        switch(opt)  
        {  
            case 'f':
                /*question_file Default to "qshort.txt";*/
                question_file = optarg;
                break;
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
                printf("Usage: %s [-f question_file] [-i IP_address] [-p port_number] [-h]\n", argv[0]);
                printf("  -f             question_file Default to qshort.txt;\n");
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

    /*
    question_file = argv[1];
    ip_add = argv[2];
    port_number = atoi(argv[3]);
    */
    //printf("Argc: %c\n", argc);
    //printf("question file: %s\n", question_file);
    //printf("ip address: %s\n", ip_add);
    //printf("port number: %i\n", port_number);

    
    int  server_fd;
    //char buffer[1024];
    struct sockaddr_in tower_addr;
    struct sockaddr_in incoming_msg_addr;
    socklen_t addr_size;


    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    memset(&tower_addr, 0, sizeof(tower_addr));
    tower_addr.sin_family      = AF_INET;
    tower_addr.sin_port        = htons(port_number);
    tower_addr.sin_addr.s_addr = inet_addr(ip_add);

    bind(server_fd,
        (struct sockaddr *) &tower_addr, 
        sizeof(tower_addr));
        

    //Establish Listen
    if(listen(server_fd,3) == 0)
        printf("Welcome to 392 Trivia!\n");
    else
        printf("Error\n");



    //read the questions
    struct Entry questions[50];
    int read = read_questions( questions, question_file);

   int game_ready = 1;
   struct Player players[MAX_CONNECTIONS]; //make all the players
    for (int i = 0; i < MAX_CONNECTIONS; i++) {
        players[i].fd = -1;
        players[i].score = 0;
        players[i].name[0] = '\0';
    }
    
    int max_socket;
    //int recvbytes = 0;
    fd_set active_fd_set;
    while(game_ready) {
        /* Zero out active fd_set */
        FD_ZERO(&active_fd_set);
        /* Add server socket to the set */
        FD_SET(server_fd, &active_fd_set);
        /* Prep for finding max socket to pass to select() */
        max_socket = server_fd;

        /* Check all fds: if not -1, add to the fd_set */
        for (int i = 0; i < MAX_CONNECTIONS; i++) {
        if (players[i].fd > -1) {
            FD_SET(players[i].fd, &active_fd_set);
            if (players[i].fd > max_socket)
                 max_socket = players[i].fd;
            }
        }

        /* Use select() to actively monitor fds */
        int select_ret;
        if ((select_ret = select(max_socket+1, &active_fd_set, NULL, NULL, NULL)) < 0) {
            perror("select()");
            exit(EXIT_FAILURE);
        }

        /* Once there's a fd that's ready,
            meaning we're unblocked from select() function,
            we start accepting connection,
            and add new fd to the army */
        if (FD_ISSET(server_fd, &active_fd_set)) {
            int newfd = accept(server_fd,
                            (struct sockaddr *)&incoming_msg_addr,
                            &addr_size);

            int slot = -1;
            for (int i = 0; i < MAX_CONNECTIONS; i++)
                if (players[i].fd == -1) { 
                    slot = i; 
                    break; 
                }

            if (slot == -1) {  //no more can be connected                   
                printf("Max connection reached!\n");
                close(newfd);
            } else {                              
                printf("New connection detected!\n"); //can add new players 
                players[slot].fd = newfd;
                players[slot].score = 0;
                players[slot].name[0] = '\0';
                const char *prompt = "Please type your name:\n";
                send(newfd, prompt, strlen(prompt), 0);
            }
        }

        for (int i = 0; i < MAX_CONNECTIONS; i++) {
            int fd = players[i].fd;
            if (fd == -1 || !FD_ISSET(fd, &active_fd_set)) 
                continue;

            char buf[256];
            int n = recv(fd, buf, sizeof buf - 1, 0);

            if (n <= 0) {                          
                printf("Lost connection!\n");
                close(fd);
                players[i].fd = -1;
                continue;
            }

            buf[n] = '\0';
            buf[strcspn(buf, "\r\n")] = '\0';      

            if (players[i].name[0] == '\0') {      //get the name of the player
                strncpy(players[i].name, buf, sizeof players[i].name - 1);
                players[i].name[sizeof players[i].name - 1] = '\0';
                printf("Hi %s!\n", players[i].name);

                int ready = 1;
                for (int k = 0; k < MAX_CONNECTIONS; k++){
                    if (players[k].fd == -1) {          
                        ready = 0;
                        break;
                    }
                    if (players[k].name[0] == '\0') {   
                        ready = 0;
                        break;
                    }
                }

                if (ready) {
                    printf("The game starts now!\n");
                    game_ready = 0;
                }
            }
        }
    }
    //START THE QUIZ WOOOOO
    for (int qno = 0; qno < read; qno++) {

        struct Entry *Q = &questions[qno];

        // print to sever
        printf("Question %d: %s\n", qno + 1, Q->prompt);
        for (int i = 0; i < 3; i++) {
            printf("%d: %s\n", i + 1, Q->options[i]);
        }

        //send to players
        char msg[2048];
        snprintf(msg, sizeof msg,
            "Question %d: %s\n"
            "Press 1: %s\n"
            "Press 2: %s\n"
            "Press 3: %s\n",
            qno + 1, Q->prompt,
            Q->options[0],
            Q->options[1],
            Q->options[2]);

        for (int i = 0; i < MAX_CONNECTIONS; i++) {
            send(players[i].fd, msg, strlen(msg), 0);
        }

        fd_set readset;
        FD_ZERO(&readset);
        int maxfd = 0;

        for (int i = 0; i < MAX_CONNECTIONS; i++) {
            int fd = players[i].fd;
            if (fd > -1) {
                FD_SET(fd, &readset);
                if (fd > maxfd) 
                    maxfd = fd;
            }
        }
        select(maxfd + 1, &readset, NULL, NULL, NULL);

        for (int i = 0; i < MAX_CONNECTIONS; i++) {
            int fd = players[i].fd;
            if (fd > -1 && FD_ISSET(fd, &readset)) {
                char buf[16];
                int n = recv(fd, buf, sizeof buf - 1, 0);
                if (n <= 0) {
                    printf("Lost connection!\n");
                    close(fd);
                    players[i].fd = -1;
                } else {
                    buf[n] = '\0';
                    int choice = buf[0] - '1';  

                    if (choice == Q->answer_idx) 
                        players[i].score++;
                    else
                        players[i].score--;
                }
                break;  
            }
        }

        //were you right????
        int ai = Q->answer_idx;
        printf("Correct answer: %s\n", Q->options[ai]);

        snprintf(msg, sizeof msg,
            "Correct answer: %s\n",
            Q->options[ai]
        );
        for (int i = 0; i < MAX_CONNECTIONS; i++) {
            if (players[i].fd > -1)
                send(players[i].fd, msg, strlen(msg), 0);
        }
    }

    //who won??
    int best = 0;
    for (int i = 1; i < MAX_CONNECTIONS; i++) {
        if (players[i].score > players[best].score) 
            best = i;
    }
    printf("Congrats, %s!\n", players[best].name);

    for (int i = 0; i < MAX_CONNECTIONS; i++) {
        if (players[i].fd > -1) 
            close(players[i].fd);
    }
    close(server_fd);
    exit(EXIT_SUCCESS);

    return 0;
} 