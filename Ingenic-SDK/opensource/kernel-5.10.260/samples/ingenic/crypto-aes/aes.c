#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <assert.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <sys/socket.h>
#include <linux/if_alg.h>
#include <errno.h>
#include "aes.h"

//#define AF_ALG 38
#define SOL_ALG 279

#define CHUNK_SIZE (64*1024)   /* 64KB 起点；必须为 AES_BLOCK_SIZE 的倍数，按需调小 */
#define AES_BLOCK_SIZE 16
#define MAX_SENDMSG_RETRY 3

void aes_crypt(unsigned char *input, int inlen, unsigned char *out,
			const unsigned char *key, unsigned char *oiv, int op, int mode, int key_len)
{
	int tfmfd = -1, opfd = -1,i;
	struct sockaddr_alg sa;
	struct iovec iov;
	struct msghdr msg;

	if (!input || !out || !key || !oiv) {
		fprintf(stderr, "aes_crypt: NULL parameter\n");
		return;
	}
	if (inlen <= 0) {
		fprintf(stderr, "aes_crypt: invalid input length %d\n", inlen);
		return;
	}
	if ((inlen % AES_BLOCK_SIZE) != 0) {
		fprintf(stderr, "aes_crypt: input length %d not multiple of %d\n", inlen, AES_BLOCK_SIZE);
		return;
	}
	if ((CHUNK_SIZE % AES_BLOCK_SIZE) != 0) {
		fprintf(stderr, "aes_crypt: CHUNK_SIZE must be multiple of %d\n", AES_BLOCK_SIZE);
		return;
	}

	for(i = 0; i < (key_len/8)/ 4; i++) {
		printf("key[%d]=0x%08x\n", i, ((unsigned int *)key)[i]);
	}
	for(i =0; i < 4; i++) {
		printf("iv[%d]=0x%08x\n", i, ((unsigned int *)oiv)[i]);
	}

	memset(&sa, 0, sizeof(sa));
	sa.salg_family = AF_ALG;
	memcpy(sa.salg_type, "skcipher", strlen("skcipher") + 1);
	if (mode == CBC)
		memcpy(sa.salg_name, "cbc(aes)", strlen("cbc(aes)") + 1);
	else
		memcpy(sa.salg_name, "ecb(aes)", strlen("ecb(aes)") + 1);

	tfmfd = socket(AF_ALG, SOCK_SEQPACKET, 0);
	if (tfmfd < 0) {
		fprintf(stderr, "aes_crypt: socket(AF_ALG) failed: %s\n", strerror(errno));
		return;
	}

	if (bind(tfmfd, (struct sockaddr *)&sa, sizeof(sa)) < 0) {
		fprintf(stderr, "aes_crypt: bind failed: %s\n", strerror(errno));
		close(tfmfd);
		return;
	}

	if (setsockopt(tfmfd, SOL_ALG, ALG_SET_KEY, key, key_len / 8) < 0) {
		fprintf(stderr, "aes_crypt: setsockopt(ALG_SET_KEY) failed: %s\n", strerror(errno));
		close(tfmfd);
		return;
	}

	opfd = accept(tfmfd, NULL, 0);
	if (opfd < 0) {
		fprintf(stderr, "aes_crypt: accept failed: %s\n", strerror(errno));
		close(tfmfd);
		return;
	}

	/* chunked loop: 使用 sendmsg 返回的实际 processed 字节数 (sret) 作为进度单位 */
	int offset = 0;
	unsigned char iv_buf[AES_BLOCK_SIZE];
	memcpy(iv_buf, oiv, AES_BLOCK_SIZE);

	/* prepare some constant sizes for control messages (IV header + iv bytes) */
	const size_t iv_payload_len = sizeof(struct af_alg_iv) + AES_BLOCK_SIZE; /* af_alg_iv + iv bytes */
	const size_t cmsg_space_op = CMSG_SPACE(sizeof(__u32));
	const size_t cmsg_space_iv = CMSG_SPACE(iv_payload_len);
	const size_t cmsg_len_op = CMSG_LEN(sizeof(__u32));
	const size_t cmsg_len_iv = CMSG_LEN(iv_payload_len);

	while (offset < inlen) {
		int remaining = inlen - offset;
		int req = (remaining < CHUNK_SIZE) ? remaining : CHUNK_SIZE;
		/* sanity: req must be block aligned */
		if ((req % AES_BLOCK_SIZE) != 0) {
			fprintf(stderr, "aes_crypt: requested chunk %d not multiple of %d\n", req, AES_BLOCK_SIZE);
			break;
		}

		/* build local msg for this chunk */
		memset(&msg, 0, sizeof(msg));
		iov.iov_base = input + offset;
		iov.iov_len  = req;
		msg.msg_iov = &iov;
		msg.msg_iovlen = 1;

		/* control buffer sized to include OP and optional IV */
		size_t cbuf_size = cmsg_space_op + ((mode == CBC) ? cmsg_space_iv : 0);
		/* allocate on stack if small, otherwise heap (cbuf_size bounded reasonably) */
		char *cbuf = NULL;
		char cbuf_stack[ (CMSG_SPACE(sizeof(__u32)) + CMSG_SPACE(sizeof(struct af_alg_iv) + AES_BLOCK_SIZE)) ];
		if (cbuf_size <= sizeof(cbuf_stack)) {
			cbuf = cbuf_stack;
		} else {
			cbuf = malloc(cbuf_size);
			if (!cbuf) {
				fprintf(stderr, "aes_crypt: malloc cbuf failed\n");
				break;
			}
		}
		memset(cbuf, 0, cbuf_size);
		msg.msg_control = cbuf;
		msg.msg_controllen = cbuf_size;

		/* set ALG_SET_OP */
		struct cmsghdr *c1 = CMSG_FIRSTHDR(&msg);
		if (!c1) {
			fprintf(stderr, "aes_crypt: CMSG_FIRSTHDR returned NULL\n");
			if (cbuf != cbuf_stack) free(cbuf);
			break;
		}
		c1->cmsg_level = SOL_ALG;
		c1->cmsg_type  = ALG_SET_OP;
		c1->cmsg_len   = cmsg_len_op;
		*(__u32 *)CMSG_DATA(c1) = (op ? ALG_OP_ENCRYPT : ALG_OP_DECRYPT);

		/* for CBC, set ALG_SET_IV (with proper length encoding) */
		if (mode == CBC) {
			struct cmsghdr *c2 = CMSG_NXTHDR(&msg, c1);
			if (!c2) {
				fprintf(stderr, "aes_crypt: CMSG_NXTHDR returned NULL for IV\n");
				if (cbuf != cbuf_stack) free(cbuf);
				break;
			}
			c2->cmsg_level = SOL_ALG;
			c2->cmsg_type  = ALG_SET_IV;
			c2->cmsg_len   = cmsg_len_iv;

			/* CMSG_DATA points at start of struct af_alg_iv; we must set ivlen and copy iv bytes after it */
			struct af_alg_iv *ivhdr = (struct af_alg_iv *)CMSG_DATA(c2);
			ivhdr->ivlen = AES_BLOCK_SIZE;
			/* copy iv bytes right after ivlen field in the data area */
			memcpy((char *)CMSG_DATA(c2) + sizeof(ivhdr->ivlen), iv_buf, AES_BLOCK_SIZE);
		}

		/* sendmsg with retry for EINTR/EAGAIN up to MAX_SENDMSG_RETRY */
		ssize_t sret = -1;
		int tries = 0;
		while (tries < MAX_SENDMSG_RETRY) {
			sret = sendmsg(opfd, &msg, 0);
			printf("send len%d\n", sret);
			if (sret >= 0) break;
			if (errno == EINTR) { tries++; continue; }
			if (errno == EAGAIN || errno == EWOULDBLOCK) {
				/* maybe temporary; small sleep and retry */
				tries++;
				usleep(1000);
				continue;
			}
			/* other errors: break and report */
			break;
		}

		if (sret < 0) {
			fprintf(stderr, "aes_crypt: sendmsg failed at offset %d req %d: %s (errno=%d)\n",
					offset, req, strerror(errno), errno);
			if (cbuf != cbuf_stack) free(cbuf);
			break;
		}
		if (sret == 0) {
			fprintf(stderr, "aes_crypt: sendmsg returned 0 at offset %d\n", offset);
			if (cbuf != cbuf_stack) free(cbuf);
			break;
		}

		/* sret bytes were queued/processed by kernel — read exactly sret bytes */
		ssize_t need = sret;
		ssize_t got = 0;
		while (got < need) {
			ssize_t r = read(opfd, out + offset + got, need - got);
			if (r < 0) {
				if (errno == EINTR) continue;
				fprintf(stderr, "aes_crypt: read failed at offset %d: %s (errno=%d)\n", offset, strerror(errno), errno);
				break;
			}
			if (r == 0) {
				/* unexpected EOF */
				fprintf(stderr, "aes_crypt: read returned 0 (EOF) at offset %d\n", offset);
				break;
			}
			printf("read %zd bytes at offset %d,need:%d,out + offset + got:%d\n", r, offset, need, offset + got);
			got += r;
		}

		if (got != need) {
			fprintf(stderr, "aes_crypt: incomplete read: got=%zd expected=%zd at offset %d\n", got, need, offset);
			if (cbuf != cbuf_stack) free(cbuf);
			break;
		}

		/* update IV for next chunk (CBC): ENC uses output tail, DEC uses input tail */
		if (mode == CBC) {
			if (need < AES_BLOCK_SIZE) {
				fprintf(stderr, "aes_crypt: processed less than one block (%zd)\n", need);
				if (cbuf != cbuf_stack) free(cbuf);
				break;
			}
			if (op) {
				memcpy(iv_buf, out + offset + need - AES_BLOCK_SIZE, AES_BLOCK_SIZE);
			} else {
				memcpy(iv_buf, input + offset + need - AES_BLOCK_SIZE, AES_BLOCK_SIZE);
			}
		}

		/* advance by actual processed bytes */
		offset += (int)need;

		if (cbuf != cbuf_stack) free(cbuf);
	}

	/* cleanup sockets */
	close(opfd);
	close(tfmfd);

	/* optional: report if not fully processed */
	if (offset != inlen) {
		fprintf(stderr, "aes_crypt: finished with offset=%d expected=%d (incomplete)\n", offset, inlen);
	} else {
		/* success */
		/* printf("aes_crypt: processed %d bytes\n", offset); */
	}
}
