#include <MQTTClient.h>
#include <stdio.h>
int main(void){
    MQTTClient client = NULL;
    MQTTClient_connectOptions opts = MQTTClient_connectOptions_initializer;
    int rc = MQTTClient_create(&client, "tcp://127.0.0.1:1883", "com5-smoke",
                               MQTTCLIENT_PERSISTENCE_NONE, NULL);
    printf("paho_create_rc=%d\n", rc);
    if (client) MQTTClient_destroy(&client);
    (void)opts;
    return rc == MQTTCLIENT_SUCCESS ? 0 : 1;
}
