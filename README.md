This project implements a simplified command line interpreter with 11 built-in commands.
The supported commands are: echo (outputs the input unchanged), prompt (changes the command prompt), time (prints the current system time), 
date (prints the current system date), touch (creates an empty file), truncate (clears the contents of a file), rm (removes a file), wc (counts words or characters),
tr (replaces or removes specified character sequences), head (prints the first N lines of input), and batch (executes commands from a file).
The interpreter supports input redirection, two types of output redirection (overwrite and append), as well as command pipelines (pipes) for connecting multiple
commands.
Additionally, the project includes a built-in invalid character checker that detects lexical errors in command lines before execution.
