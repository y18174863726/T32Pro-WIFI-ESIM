#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <openssl/rsa.h>
#include <openssl/err.h>
#include <openssl/evp.h>
#include <openssl/sha.h>

#include "scboot_rsa_tool.h"

#define FILE_BUF_SIZE           1*1024*1024

#define SPL_HEAD_TOTAL_SIZE     2048  // 2KB
#define SPL_HEAD_INFO_SIZE      512
#define RSA_SIGN_SIZE           512
#define RSA_KEY_SIZE            512

#define SPL_HEAD_INFO_OFFSET    (0)
#define RSA_SIGN_OFFSET         (SPL_HEAD_INFO_OFFSET + SPL_HEAD_INFO_SIZE)
#define RSA_KEY_OFFSET          (RSA_SIGN_OFFSET + RSA_SIGN_SIZE)
#define SPL_BIN_OFFSET          (SPL_HEAD_TOTAL_SIZE)

#define SPL_SFC_CRC_OFFSET      9
#define SPL_SFC_LENGTH_OFFSET   12
#define SPL_MSC_CHECK_OFFSET    12
#define SPL_MSC_LENGTH_OFFSET   8

#define SPL_ENV_OFFSET          256

#define NEW_RSA_N_SHA_FILE "./out/rsa_mod_n_sha256.bin"
#define NEW_RSA_N_FILE "./out/rsa_mod_n.bin"

enum {
	CFG_SFC,
	CFG_MSC,
};

#define BLSWAP32(val)		\
	((uint32_t)((((uint32_t)(val) & (uint32_t)0x000000ffU) << 24) |		\
		(((uint32_t)(val) & (uint32_t)0x0000ff00U) <<	8) |	\
		(((uint32_t)(val) & (uint32_t)0x00ff0000U) >>	8) |	\
		(((uint32_t)(val) & (uint32_t)0xff000000U) >> 24)))

static void useage(char *bin)
{
	printf("%s file_name=[file_path] pri_pem=[file_path] cfg_type=[type]\n", bin);
}

unsigned int get_spl_size(void *buffer, unsigned int cfg_type)
{
	unsigned int spl_len = 0;
	unsigned int env_len = 0;
	unsigned int *p32 = (unsigned int *)buffer;
	char valid_id[4] = {'I', 'N', 'G', 'E'};

	unsigned int spl_len_index;
	unsigned int spl_env_index;

	if(cfg_type == CFG_SFC) {
		spl_len_index = SPL_SFC_LENGTH_OFFSET / 4;
	} else if(cfg_type == CFG_MSC) {
		spl_len_index = SPL_MSC_LENGTH_OFFSET / 4;
	}
	spl_env_index = SPL_ENV_OFFSET / 4;

	/* 从SPL的头信息中获取SPL的长度 */
	spl_len = p32[spl_len_index];

	/* 64 字节对齐 */
	if(spl_len & 63) {
		printf("before spl_len = %d (0x%x)\n",spl_len, spl_len);
		spl_len = ((spl_len + 63) & (~63));
		p32[spl_len_index] = spl_len;
	}

	/* 从SPL的ENV参数中获取SPL的长度 */
	if (p32[spl_env_index] != *(unsigned int *)valid_id)
		return spl_len;

	env_len = p32[spl_env_index + 1];
	if(env_len) {
		/* 64 字节对齐 */
		if(env_len & 63) {
			printf("before envlen = %d (0x%x)\n",env_len, env_len);
			env_len = ((env_len + 63) & (~63));
			p32[spl_env_index + 1] = env_len;
		}

		spl_len = env_len;
		p32[spl_len_index] = env_len;
	}

	return spl_len;
}

void print_usage(const char *program_name) {
	fprintf(stderr, "Usage: %s [options]\n", program_name);
	fprintf(stderr, "Options:\n");
	fprintf(stderr, "  -in <file>               Input signature file\n");
	fprintf(stderr, "  -key <file>              Signature private key file\n");
	fprintf(stderr, "  -bits <2048|3072|4096>   Key length, must be 2048 or 3072 or 4096\n");
	fprintf(stderr, "  -cfg <sfc|msc>           Uboot cfg, sfc or msc\n");
	exit(EXIT_FAILURE);
}

int main(int argc, char *argv[])
{
	char *in_filename = NULL;
	char *priv_key_pem = NULL;
	unsigned int rsa_len;
	unsigned int cfg_type;
	int i;

	// Parse command line arguments
	for (int i = 1; i < argc; i += 2) {
		if (i + 1 >= argc) {
			fprintf(stderr, "Missing parameter value: %s\n", argv[i]);
			print_usage(argv[0]);
		}

		if (strcmp(argv[i], "-in") == 0) {
			in_filename = argv[i+1];
		} else if (strcmp(argv[i], "-key") == 0) {
			priv_key_pem = argv[i+1];
		} else if (strcmp(argv[i], "-bits") == 0) {
			if (strcmp(argv[i+1], "2048") == 0) {
				rsa_len = 256;
			} else if (strcmp(argv[i+1], "3072") == 0) {
				rsa_len = 384;
			} else if (strcmp(argv[i+1], "4096") == 0) {
				rsa_len = 512;
			} else {
				fprintf(stderr, "Invalid key length: %s\n", argv[i+1]);
				print_usage(argv[0]);
			}
		} else if (strcmp(argv[i], "-cfg") == 0) {
			if (strcmp(argv[i+1], "sfc") == 0) {
				cfg_type = CFG_SFC;
			} else if (strcmp(argv[i+1], "msc") == 0) {
				cfg_type = CFG_MSC;
			} else {
				fprintf(stderr, "Invalid cfg: %s\n", argv[i+1]);
				print_usage(argv[0]);
			}
		} else {
			fprintf(stderr, "Invalid option: %s\n", argv[i]);
			print_usage(argv[0]);
		}
	}

	if(in_filename == NULL || priv_key_pem == NULL ) {
		printf("there is no file\n");
		return -1;
	}

	FILE *in_file = fopen(in_filename, "rb");
	if (!in_file) {
		perror("Failed to open input file");
		exit(EXIT_FAILURE);
	}

	fseek(in_file, 0, SEEK_END);
	int in_file_len = ftell(in_file);

	uint8_t *file_buf = (uint8_t *)malloc(in_file_len);
	if (!file_buf) {
		fprintf(stderr, "Memory allocation failed\n");
		fclose(in_file);
		exit(EXIT_FAILURE);
	}

	fseek(in_file, 0, SEEK_SET);
	size_t bytes_read = fread(file_buf, 1, in_file_len, in_file);
	if(bytes_read != in_file_len) {
		printf("get file error\n");
		fclose(in_file);
		return -1;
	}

	unsigned int spl_len = get_spl_size(file_buf, cfg_type);
	if (spl_len <= 0 || spl_len > 128*1024) {
		printf("SPL Size Invalid (%d)\n", spl_len);
		return -1;
	}
	printf("spl_len = %d (0x%x)\n",spl_len, spl_len);

	unsigned int spl_bin_len = spl_len - SPL_HEAD_TOTAL_SIZE;
	/* spl buf */
	uint8_t *spl_buf = (uint8_t *)malloc(spl_bin_len);
	/* spl 做sha值*/
	uint8_t *spl_sha = (uint8_t *)malloc(SHA256_DIGEST_LENGTH);
	/* 对modulus n做sha值*/
	uint8_t *rsa_n_sha = (uint8_t *)malloc(SHA256_DIGEST_LENGTH);

	memset(spl_buf, 0, spl_bin_len);
	memset(spl_sha, 0, SHA256_DIGEST_LENGTH);
	memset(rsa_n_sha, 0, SHA256_DIGEST_LENGTH);

	memcpy(spl_buf, file_buf + SPL_BIN_OFFSET, spl_bin_len);
	int shalen = get_sha256(spl_buf, spl_bin_len, spl_sha, SHA256_DIGEST_LENGTH);
	if(shalen < 0) {
		return -1;
	}

	/* printf("SPL SHA256:\n"); */
	/* for(i = 0; i < shalen; i++) { */
		/* printf("0x%02x, ", spl_sha[i]); */
		/* if (i % 16 == 15) */
			/* printf("\n"); */
	/* } */

	uint8_t *module= (uint8_t *)malloc(rsa_len);
	uint8_t *pribuf = (uint8_t *)malloc(rsa_len);
	uint8_t *ebuf = (uint8_t *)malloc(4);

	memset(module, 0x0, rsa_len);
	memset(pribuf, 0x0, rsa_len);
	memset(ebuf, 0x0, 4);

	int ret = get_module_and_e(priv_key_pem, module, rsa_len, ebuf, 4);
	if(ret < 0) {
		printf("get module error\n");
		return -1;
	}

	ret = pri_encrypt(priv_key_pem, spl_sha, shalen, pribuf, rsa_len);
	if(ret < 0) {
		printf("rsa pri_encrypt error\n");
		return -1;
	}

	//输入转换word大小端
	uint32_t *module_32 = (uint32_t *)module;
	uint32_t *pribuf_32 = (uint32_t *)pribuf;
	for (i = 0; i < rsa_len/4; i++) {
		module_32[i] = BLSWAP32(module_32[i]);
		pribuf_32[i] = BLSWAP32(pribuf_32[i]);
	}

	shalen = get_sha256(module, rsa_len, rsa_n_sha, SHA256_DIGEST_LENGTH);
	if(shalen < 0) {
		return -1;
	}

	uint32_t *rsa_n_sha_32 = (uint32_t *)rsa_n_sha;
	for (i = 0; i < SHA256_DIGEST_LENGTH / 4; i++) {
		rsa_n_sha_32[i] = BLSWAP32(rsa_n_sha_32[i]);
	}

	printf("RSA N SHA256:\n");
	for (i = 0; i < SHA256_DIGEST_LENGTH; i = i + 4) {
		printf("0x%08x, ", *(uint32_t *)&rsa_n_sha[i]);
		if (i % 32 == 28)
			printf("\n");
	}

	printf("RSA E: %d\n", *(uint32_t *)ebuf);

	printf("RSA N MOD:\n");
	for (i = 0; i < rsa_len; i = i + 4) {
		printf("0x%08x, ", *(uint32_t *)&module[i]);
		if (i % 32 == 28)
			printf("\n");
	}

	printf("SPL Encrypted Signature:\n");
	for (i = 0; i < rsa_len; i = i + 4) {
		printf("0x%08x, ", *(uint32_t *)&pribuf[i]);
		if (i % 32 == 28)
			printf("\n");
	}

	memcpy(file_buf + RSA_SIGN_OFFSET, pribuf, rsa_len);
	if(rsa_len == 256) {
		memcpy(file_buf + RSA_SIGN_OFFSET + 256, module, rsa_len);
	} else {
		memcpy(file_buf + RSA_SIGN_OFFSET + 512, module, rsa_len);
	}

	size_t filename_len = strlen(in_filename) + strlen("out/.signed") + 1;
	char *new_file_name = malloc(filename_len);
	snprintf(new_file_name, filename_len, "out/%s.signed", in_filename);

	save_buf_to_file(new_file_name, file_buf, in_file_len);
	save_buf_to_file(NEW_RSA_N_SHA_FILE, rsa_n_sha, SHA256_DIGEST_LENGTH);
	save_buf_to_file(NEW_RSA_N_FILE, module, rsa_len);

	printf("signature success\n");

	return 0;
}
