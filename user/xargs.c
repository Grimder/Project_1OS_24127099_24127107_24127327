#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/param.h"

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(2, "Usage: xargs <command> [args...]\n");
        exit(1);
    }

    char *xargv[MAXARG];
    int xargc = 0;
    int start_arg =1;
    if(argc >=3 && strcmp(argv[1],"-n")==0){
	start_arg=3;
    }
    if(start_arg >=argc){
	fprintf(2,"Usage: xargs <command> [args...]\n");
   	exit(1); 
   }
    for (int i = start_arg; i < argc; i++) {
        xargv[xargc++] = argv[i];
    }

    char buf[512]; 
    char ch;
    int buf_idx = 0;
    int read_len;

    while ((read_len = read(0, &ch, 1)) > 0) {
        if (ch == '\n') {
            buf[buf_idx] = '\0';
            xargv[xargc] = buf;    
            xargv[xargc + 1] = 0;  

            if (fork() == 0) {
                exec(xargv[0], xargv);
                fprintf(2, "exec %s failed\n", xargv[0]);
                exit(1);
            } else {
                wait(0);
            }
            buf_idx = 0; 
        } else {
            buf[buf_idx++] = ch;
        }
    }
    if (buf_idx > 0) {
        buf[buf_idx] = '\0';
        xargv[xargc] = buf;
        xargv[xargc + 1] = 0;
        
        if (fork() == 0) {
            exec(xargv[0], xargv);
            fprintf(2, "exec %s failed\n", xargv[0]);
            exit(1);
        } else {
            wait(0);
        }
    }

    exit(0);
}
