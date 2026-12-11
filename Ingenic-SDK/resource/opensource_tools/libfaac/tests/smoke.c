#include <faac.h>
#include <stdio.h>
int main(void){ unsigned long n=0; faacEncHandle h=faacEncOpen(8000,1,&n,&n); if(h) faacEncClose(h); puts("faac ok"); return h?0:1; }
