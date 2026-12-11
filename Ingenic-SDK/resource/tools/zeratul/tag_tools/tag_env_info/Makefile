all:
	mips-linux-gnu-gcc -o tag_env_info env_management.c tag_env_info.c -I./ -lpthread -lm -muclibc
	mips-linux-gnu-strip tag_env_info

clean:
	rm tag_env_info -f
