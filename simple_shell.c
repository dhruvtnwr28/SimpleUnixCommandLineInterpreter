#include<stdio.h>
#include<string.h>
#include<stdlib.h>
#include<unistd.h>
#include<sys/types.h>
#include<sys/time.h>
#include<sys/wait.h>
#include<readline/readline.h>
#include<readline/history.h>

#define MAX_INPUT_SIZE 1000
#define MAX_HISTORY_SIZE 1000


typedef struct {
    char command[MAX_INPUT_SIZE];
    pid_t pid;
    clock_t start_time, end_time;
    double duration;
} command_info;

command_info command_history[MAX_INPUT_SIZE];
int history_index = 0;

void shell(){
    printf("\033[H\033[J");
    printf("THIS IS SIMPLE SHELL\n");
    printf("\n");
    sleep(1);
}

int Command(char *string) {
    char *buffer;

    buffer = readline("$"); // Use readline for user input
    if (buffer == NULL) {
        return 1; // Handle EOF
    }
    
    // Add the input to the command history
    if (strlen(buffer) > 0) {
        add_history(buffer);
    }
    
    // Copy the input to str and remove the trailing newline
    strcpy(string, buffer);
    free(buffer); // Free the buffer allocated by readline
    return 0;
}

int create_new_process(char *command){
    pid_t pid = fork();
    return pid;
}

void exec_args(char** parsed) {
    
    clock_t start_time, end_time;


    start_time = clock();
    int status = create_new_process(parsed[0]);
    end_time = clock();

    double duration = (end_time - start_time);


    switch(status){
        case -1:
            perror("fork");
            break;

        case 0:
            if (execvp(parsed[0], parsed) < 0) {
                perror("execvp");
                exit(EXIT_FAILURE);
            }
            break;

        default:
            int parent_status;
            pid_t wpid = waitpid(status, &parent_status, 0);
            if (wpid == -1) {
                perror("waitpid");
            } 
            else {
                if (WIFEXITED(parent_status)){
                        printf(" Child process exited with status %d\n", WEXITSTATUS(parent_status));

                        if (history_index < MAX_HISTORY_SIZE) {
                            strncpy(command_history[history_index].command, parsed[0], MAX_INPUT_SIZE);
                            command_history[history_index].pid = status;
                            command_history[history_index].start_time = start_time;
                            command_history[history_index].end_time = end_time;
                            command_history[history_index].duration = duration;
                            history_index++;
                        } 
                        else {
                            printf("History is full\n");
                        }
                }
            }
            break;
    }
}


void exec_piped_args(char** parsed, char** parsed_pipe) {
    // 0 is read end, 1 is write end
    int pipefd[2];
    pid_t pipe1, pipe2;
    clock_t start_time1, end_time1;


    if (pipe(pipefd) < 0) {
        perror("Could not initialized pipe");
        return;
    }

    start_time1 = clock();
    pipe1 = create_new_process(parsed[0]);
    end_time1 = clock();
    double duration1 = (end_time1 - start_time1);
    switch(pipe1){
        case -1: 
            perror("could not fork");
            return;

        case 0:
            close(pipefd[0]);
            dup2(pipefd[1], STDOUT_FILENO);
            close(pipefd[1]);
    
            if (execvp(parsed[0], parsed) < 0) {
                perror("execvp failed for comand 1");
                exit(EXIT_FAILURE);
            }
            break;
        
        default:
            clock_t start_time2, end_time2;
            start_time2 = clock();
            pipe2 = create_new_process(parsed[0]);
            end_time2 = clock();
            double duration2 = (end_time2 - start_time2);
    
            switch(pipe2){
                case -1:
                    perror("Could not fork");
                    return;

                case 0:
                    close(pipefd[1]);
                    dup2(pipefd[0], STDIN_FILENO);
                    close(pipefd[0]);
        
                    if (execvp(parsed_pipe[0], parsed_pipe) < 0) {
                        perror("execvp failed for comand 2");
                        exit(EXIT_FAILURE);
                    }

                default:
                    close(pipefd[0]);  
                    close(pipefd[1]);
        
                    int parent_status1, parent_status2;

                    pid_t wpid1 = (pipe1, &parent_status1, 0);

                    if (wpid1 == -1) {
                        perror("waitpid 1 = -1");
                    }
                    else {
                        if (WIFEXITED(parent_status1)) {
                            printf("Child process exited with status %d\n", WEXITSTATUS(parent_status1));

                            if (history_index < MAX_HISTORY_SIZE) {
                                strncpy(command_history[history_index].command, parsed[0], MAX_INPUT_SIZE);
                                command_history[history_index].pid = pipe1;
                                command_history[history_index].start_time = start_time1;
                                command_history[history_index].duration = duration1;
                                history_index++;
                            }
                            else {
                                printf("History is full\n");
                            }
                        }
                    }

                    pid_t wpid2 = waitpid(pipe2, &parent_status2, 0);

                    if (wpid2 == -1) {
                        perror("waitpid 2 = -1");
                    } 
                    else {

                        if (WIFEXITED(parent_status2)) {
                            printf("Child process exited with status %d\n", WEXITSTATUS(parent_status2));

                            if (history_index < MAX_HISTORY_SIZE) {
                                strncpy(command_history[history_index].command, parsed_pipe[0], MAX_INPUT_SIZE);
                                command_history[history_index].pid = pipe2;
                                command_history[history_index].start_time = start_time2;
                                command_history[history_index].duration = duration2;
                                history_index++;
                            }
                            else {
                                printf("History is full\n");
                            }
                        }
                    }
            }
    }
}

int command_handler(char** parsed) {
    int i, switch_arg = 0;
    char* list_Of_commands[3];  // Increased from 2 → 3
    char* username;

    list_Of_commands[0] = "cd";
    list_Of_commands[1] = "exit";
    list_Of_commands[2] = "history";  // Added history command

    i = 0;
    while (i < 3) {
        if (strcmp(parsed[0], list_Of_commands[i]) == 0) {
            switch_arg = i + 1;
            break;
        }
        i++;
    }

    switch (switch_arg) {
        case 1: // cd
            if (parsed[1] == NULL) {
                char* home = getenv("HOME");
                if (home != NULL) {
                    chdir(home);
                } else {
                    perror("HOME environment variable not set.\n");
                }
            }
            else {
                if (chdir(parsed[1]) != 0) {
                    perror("cd");
                }
            }
            return 1;

        case 2: // exit
            printf("\nCommand HISTORY\n");
            int temp;
            int i = 0;
            while (i < history_index) {
                printf("Command: %s\n", command_history[i].command);
                printf("PID: %d\n", command_history[i].pid);
                printf("Execution Time: %.6f seconds\n", command_history[i].duration);
                temp++;
                i++;
            }

            printf("\nShell Closed\n");
            exit(0);

        case 3: // history
            printf("\n--- Command History ---\n");
            int temp2;
            int i2 = 0;
            while (i2 < history_index) {
                printf("%d: %s\n", i2 + 1, command_history[i2].command);
                temp2++;
                i2++;
            }

            return 1;

        default:
            break;
    }

    return 0;
}

int parse_pipe(char* string, char** string_piped)
{
    
    int pipe_count = 0;
    int a = 0;
    while (string[a] != '\0') {
        if (string[a] == '|') {
            pipe_count++;
        }
        a++;
    }
    
	int i = 0;
    
	while (i < pipe_count+1) {
		string_piped[i] = strsep(&string, "|");
		if (string_piped[i] == NULL){
			break;
        }
        i++;
	}

	if (pipe_count == 0)
		return 0; // returns zero if no pipe is found.
	else {
		return 1;
	}
}

void parse_space(char* string, char** parsed){
    int i = 0;
	while ( i < MAX_INPUT_SIZE) {
		parsed[i] = strsep(&string, " ");

		if (parsed[i] == NULL){
			break;
        }

		if (strlen(parsed[i]) == 0){
			continue;
        }

        i++;
	}
}


int string_read(char* string, char** parsed, char** parsed_pipe){

	char* string_piped[2];
	int pipe = 0;

	pipe = parse_pipe(string, string_piped);

	if (pipe) {
		parse_space(string_piped[0], parsed);
		parse_space(string_piped[1], parsed_pipe);

	} else {

		parse_space(string, parsed);
	}

	return command_handler(parsed) ? 0 : 1 + pipe;
}

int main(){
    char string[MAX_INPUT_SIZE];
    char *parsed_args[MAX_INPUT_SIZE];
    char*parsed_piped_args[MAX_INPUT_SIZE];
    char a[1000];
    int flag=0;

    shell();

    do{
        getcwd(a,sizeof(a));
        printf("\n %s",a);

        if (Command(string)){
            continue;
        }
        flag = string_read(string,parsed_args,parsed_piped_args);

		if (flag == 1){
			exec_args(parsed_args);
        }

		if (flag == 2){
			exec_piped_args(parsed_args, parsed_piped_args);
        }
        
    } while (1);
    
	return 0;
}
