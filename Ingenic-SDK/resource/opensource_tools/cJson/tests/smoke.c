#include <cjson/cJSON.h>
#include <stdio.h>
int main(void){ cJSON *o=cJSON_Parse("{\"ok\":true}"); puts(o?"cJSON ok":"cJSON failed"); cJSON_Delete(o); return o?0:1; }
