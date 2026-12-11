#include <openssl/opensslv.h>
#include <stdio.h>
int main(void){ puts(OPENSSL_VERSION_TEXT); return 0; }
