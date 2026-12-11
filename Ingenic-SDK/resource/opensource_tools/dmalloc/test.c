/*************************************************************************
    > File Name: test.c
    > Author: Damon
    > Mail: damon.jszhang@ingenic.com
    > Created Time: Sat 10 May 2025 02:27:14 PM CST
 ************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef DMALLOC
#include <dmalloc.h>
#endif

int main(int argc, char **argv)
{

    char *str;

    str = malloc(5);

    str = malloc(6);

    return 0;
}
