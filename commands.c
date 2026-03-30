#include"main.h"
char *builtins[] = {"printf", "read", "cd", "pwd", "pushd", "popd", "dirs", "let", "eval",
						"set", "unset", "export", "declare", "typeset", "readonly", "getopts", "source",
						"exit", "exec", "shopt", "caller", "true", "type", "hash", "bind", "help", NULL};


void execute_internal_commands(char *input_string)
{
    char *command = get_command(input_string);

    if(strcmp(command, "exit") == 0)
    {
        exit(0);
    }
    else if(strcmp(command, "pwd") == 0)
    {
        char buffer[100];
        getcwd(buffer, sizeof(buffer));
        printf("%s\n", buffer);
    }
    else if(strcmp(command, "cd") == 0)
    {
        char *path = strtok(input_string, " ");
        path = strtok(NULL, " ");

        if(path == NULL)
        {
		path = getenv("HOME");
        }
	chdir(path);
    }
}

char *get_command(char *input_string)
{
	static char command[25];
	memset(command, 0, sizeof(command));
	int i =0;
	//fetch the first word of the input string
	while(input_string[i] != ' ' && input_string[i] != '\0')
	{
		command[i] = input_string[i];
		i++;
	}
	command[i] = '\0';
	return command;
}
int check_command_type(char *command)
{
	int i = 0;
	//chek the command is BUILTIN
	while(builtins[i] != NULL)
	{
		if(strcmp(builtins[i], command) == 0)
			return BUILTIN;
		i++;
	}
	//take the commands from the external_commands.txt and compare it
	//1.open external_commands.txt in readonly mode
	//2.read the file contents line by line
	//3.compare the our commands with the file content
	//4.if it matches return EXTERNAL
	//5.if it doesn't match continue with the next line of the file (should repeat this until reaches EOF)
	//6.at last should return NO_COMMAND 
	/* Check external commands */
    	FILE *fp = fopen("external_commands.txt", "r");

   	 if(fp == NULL)
   	 {
        	perror("File open failed");
       		return NO_COMMAND;
	 }

    	 char ext_cmd[50];

   	 while(fscanf(fp, "%s", ext_cmd) != EOF)
   	 {
        	if(strcmp(ext_cmd, command) == 0)
       		{
           		 fclose(fp);
           		 return EXTERNAL;
       		}
    	 }

    	 fclose(fp);

   	 return NO_COMMAND;
}



	
