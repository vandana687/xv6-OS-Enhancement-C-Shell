#include "user.h"

int main(int argc, char *argv[]) {
    int initial = getreadcount();
    printf("Initial readcount: %d\n", initial);

    int fd = open("README", 0); 
    char buf[100];
    int n = read(fd, (void*)buf, 100);
    (void)n;
    close(fd);

    int after = getreadcount();
    printf("After reading 100 bytes: %d\n", after);
    if(after - initial == 100)
        printf("Test Passed!\n");
    else
        printf("Test Failed!\n");
    exit(0);
}
