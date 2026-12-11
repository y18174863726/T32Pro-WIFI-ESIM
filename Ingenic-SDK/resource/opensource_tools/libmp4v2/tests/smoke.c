#include <mp4v2/mp4v2.h>
#include <mp4v2/project.h>
#include <stdio.h>
int main(void){
    MP4FileHandle h = MP4Create("/tmp/com5-mp4v2-smoke.mp4", 0);
    if (!h) { puts("mp4_create_failed"); return 1; }
    MP4Close(h, 0);
    puts(MP4V2_PROJECT_version);
    return 0;
}
