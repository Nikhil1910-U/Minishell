#include"main.h"

SLL *head = NULL;
int job_count = 0;
int child_pid = 0;
char current_command[25];
int status;
pid_t pid;
int job_id = 1;
void signal_handler(int signum)
{
	int pid;
        if(signum == SIGINT)
        {
                //if the pid value is 0 means there is no foreground process is running
                if(child_pid == 0)
                {
                        //print the command prompt again
                        printf("\n%s", prompt);
                        fflush(stdout);
                }
        }
        else if(signum == SIGTSTP)
        {
                if(child_pid > 0)
                {
                        printf("\n");
			kill(child_pid, SIGTSTP);   // stop the child process
                        insert_at_first(child_pid, current_command, "Stopped");
                        printf("[%d]+  Stopped         %s\n", head->job_id, head->command);
			child_pid = 0;
        		fflush(stdout);
                }
        }
        else if(signum == SIGCHLD)
        {
		while((pid = waitpid(-1, &status, WNOHANG)) > 0)
		{
			SLL *temp = head;
    			while(temp)
    			{
        			if(temp->pid == pid)
        			{
					printf("\n[%d]+ Done         %s\n", temp->job_id, temp->command);
            				strcpy(temp->status, "Done"); // mark as finished
					cleanup_done_jobs();
                			printf("%s", prompt);
                			fflush(stdout);
                			break;
        			}
        			temp = temp->link;
  			}
		}
        }
}
void scan_input(char *prompt, char *input_string)
{
	char *args[20];
	int i = 0;
	char *token = strtok(input_string, " \t\n");
	while(token != NULL && i < 19)
	{
    	args[i++] = token;
   	token = strtok(NULL, " \t\n");
	}
	args[i] = NULL;

    while(1)
    {
        printf("%s", prompt);
	fflush(stdout);

	if(fgets(input_string, 1024, stdin) == NULL)
	{
    	// Ctrl+D pressed means (EOF), exit shell
    		printf("\n");
    		exit(0);
	}

	// Remove trailing newline
	input_string[strcspn(input_string, "\n")] = 0;

	// If user pressed Enter without typing anything
	if(strlen(input_string) == 0)
	{
    		continue; // skip execution and print prompt again
	}

	//special variables
	if(strcmp(input_string, "echo $?") == 0)
	{
   		printf("%d\n", WEXITSTATUS(status));
    		continue;
	}
	else if(strcmp(input_string, "echo $$") == 0)
	{
    		printf("%d\n", getpid());
    	continue;
	}
	else if(strcmp(input_string, "echo $SHELL") == 0)
	{
    	printf("%s\n", getenv("SHELL"));
    	continue;
	}

        //Prompt change

        if(strncmp(input_string, "PS1=", 4) == 0)
        {
            if(input_string[4] != ' ')
            {
                strcpy(prompt, input_string + 4);
            }
            else
            {
                printf("command not found\n");
            }

            continue;
        }
	if(strchr(input_string, '|') != NULL)  //pipe check
        {
            execute_pipe(input_string);
            continue;
        }
        char *command = get_command(input_string);

        //for jobs, fg and bg

        if(strcmp(command, "jobs") == 0)
        {
            print_jobs();
            continue;
        }
	else if(strcmp(command, "fg") == 0)
	{
            fg_command();
            continue;
 	}

	else if(strcmp(command, "bg") == 0)
	{
            bg_command();
            continue;
 	}

        int ret_command = check_command_type(command);


        if(ret_command == BUILTIN)
        {
            execute_internal_commands(input_string);
        }

        //external commands
        else if(ret_command == EXTERNAL)
        {
	    int background = 0;
	    char *amp = strchr(input_string, '&');
	    if(amp)
	    {
       		background = 1;
    		*amp = '\0';
	    }
            strcpy(current_command, input_string);

            pid = fork();
	    if(pid < 0)
	    {
    		perror("fork failed");
    		return;
	    }
            child_pid = pid;

            if(pid == 0)   //child process
            {
		setpgid(0,0);
                signal(SIGINT, SIG_DFL);
		signal(SIGTSTP, SIG_DFL);

                char *argv[20];
                char temp[100];
                int i = 0;

                strcpy(temp, input_string);

                argv[i] = strtok(temp, " ");

                while(argv[i] != NULL)
                {
                    i++;
                    argv[i] = strtok(NULL, " ");
                }

                execvp(argv[0], argv);

                printf("Command execution failed\n");
                exit(1);
            }
	  
            else
            {
		    if(background == 0) // foreground
		    {
    			child_pid = pid; // set before waitpid
    			waitpid(pid, &status, WUNTRACED); // wait, allows Ctrl+Z
    			child_pid = 0; // reset after process ends or stopped
		    }
		    else // background
		    {
			// Append & only for background jobs
        		char bg_command[100];
        		strcpy(bg_command, input_string);
        		strcat(bg_command, " &");       // add & at end

        		insert_at_first(pid, bg_command, "Running"); // store with &
        		printf("[%d] %d\n", head->job_id, pid);
        		child_pid = 0; // reset, no foreground process
		    }
		    cleanup_done_jobs();
            }
        }
	else if(ret_command == NO_COMMAND)
        {
            printf("Command not found\n");
        }
    }
}


void insert_at_first(int pid, char *cmd, char *job_status)
{
    SLL *new = malloc(sizeof(SLL));
    if(!new) return;

    new->pid = pid;
    new->job_id = job_id++;
    strcpy(new->command, cmd);
    strcpy(new->status, job_status);
    new->link = head;
    head = new;
}
void delete_at_first()
{
    if(head == NULL)
    {
        return;
    }

    SLL *temp = head;

    head = head->link;

    free(temp);
}
      
void print_jobs()
{
    if(head == NULL)
    {
        printf("No background jobs\n");
        return;
    }
    SLL *temp = head;

    while(temp != NULL)
    {
	char *ampersand = ""; // default empty

        // If job is Running, show & at the end
        if(strcmp(temp->status, "Running") == 0)
            ampersand = " &";

        if(temp == head)
        {
            printf("[%d]+  %s         %s\n",
                    temp->job_id,
                    temp->status,
                    temp->command);
        }
        else if(temp->link == NULL)
        {
            printf("[%d]   %s         %s\n",
                    temp->job_id,
                    temp->status,
                    temp->command);
        }
        else
        {
            printf("[%d]-  %s         %s\n",
                    temp->job_id,
                    temp->status,
                    temp->command);
        }

        temp = temp->link;
    }
}

void execute_pipe(char *input_string)
{
    char *commands[20];
    int n = 0;

    // split commands by |
    commands[n] = strtok(input_string, "|");
    while(commands[n] != NULL)
    {
        n++;
        commands[n] = strtok(NULL, "|");
    }

    int fd[2];
    int prev_fd = -1;

    for(int i = 0; i < n; i++)
    {
        if(i < n-1)
            pipe(fd);

        pid_t pid = fork();

        if(pid == 0) // child
        {
            if(prev_fd != -1)
            {
                dup2(prev_fd, 0);
                close(prev_fd);
            }

            if(i < n-1)
            {
                dup2(fd[1], 1);
                close(fd[0]);
                close(fd[1]);
            }

            char *argv[20];
            char temp[100];
            int j = 0;

            strcpy(temp, commands[i]);

            argv[j] = strtok(temp, " ");
            while(argv[j] != NULL)
            {
                j++;
                argv[j] = strtok(NULL, " ");
            }

            execvp(argv[0], argv);
            perror("exec failed");
            exit(1);
        }

        if(prev_fd != -1)
            close(prev_fd);

        if(i < n-1)
        {
            close(fd[1]);
            prev_fd = fd[0];
        }
    }

    // parent waits for all children
    for(int i = 0; i < n; i++)
        wait(NULL);
}
void cleanup_done_jobs()
{
    SLL *temp = head, *prev = NULL;

    while(temp)
    {
        if(strcmp(temp->status, "Done") == 0)
        {
            if(prev == NULL)
                head = temp->link;
            else
                prev->link = temp->link;

            SLL *to_free = temp;
            temp = temp->link;
            free(to_free);
        }
        else
        {
            prev = temp;
            temp = temp->link;
        }
    }
    if(head == NULL)
    {
        job_id = 1;
    }
}
void fg_command()
{
    if(head == NULL)
    {
        printf("No jobs\n");
        return;
    }

    SLL *temp = head;

    child_pid = temp->pid;

    kill(temp->pid, SIGCONT);

    printf("%s\n", temp->command);

    int status;
    waitpid(temp->pid, &status, WUNTRACED);

    if(WIFSTOPPED(status))
    {
        strcpy(temp->status, "Stopped");
    }
    else
    {
        delete_at_first();
	if(head == NULL)
	{
		job_id = 1;
	}
    }

    child_pid = 0;
}

void bg_command()
{
    if(head == NULL) { printf("No stopped jobs\n"); return; }

    SLL *temp = head;
    while(temp && strcmp(temp->status, "Stopped") != 0)
        temp = temp->link;

    if(temp == NULL) { printf("No stopped jobs\n"); return; }

    kill(temp->pid, SIGCONT);
    strcpy(temp->status, "Running");

    if(strchr(temp->command, '&') == NULL)
        strcat(temp->command, " &");

    printf("[%d]+ %s\n", temp->job_id, temp->command);
}
