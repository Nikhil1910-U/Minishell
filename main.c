#include<stdio.h>
#include "main.h"

char prompt[25] = "minishell$";

int main()
{
    char input_string[100];
    system("clear");

    signal(SIGINT, signal_handler);
    signal(SIGTSTP, signal_handler);
    signal(SIGCHLD, signal_handler);

    scan_input(prompt, input_string);
     return 0;
}


