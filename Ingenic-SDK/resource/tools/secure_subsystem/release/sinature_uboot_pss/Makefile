BIN=scboot_tool
BIN_SRC=scboot_tool.c scboot_rsa_tool.c
BINCHECK=check_pss
BINCHECK_SRC=check_pss.c scboot_rsa_tool.c pss.c rsa.c bignum.c
CC=gcc

all:
	${CC} ${BIN_SRC} -o ${BIN} -lssl -lcrypto
	${CC} ${BINCHECK_SRC} -o ${BINCHECK} -lssl -lcrypto

.PHONEY:clean
clean:
	rm -f *.o *~
	rm -f ${BIN} ${BINCHECK}
