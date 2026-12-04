#include <stdio.h>
#include <sys/utsname.h>

int main(void)
{
    struct utsname info;

    printf("Hello World from Quectel Pi M2!\n");
    printf("This program was built by the official M2 Buildroot SDK.\n");
    if (uname(&info) == 0) {
        printf("System: %s %s\n", info.sysname, info.release);
        printf("Machine: %s\n", info.machine);
    }
    return 0;
}
