#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdint.h>
#include <string.h>
#include <openssl/rsa.h>
#include <openssl/err.h>
#include <openssl/evp.h>
#include <openssl/sha.h>

#include <openssl/sha.h>

#include "pss.h"
#include "rsa.h"
#include "bignum.h"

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

enum {
	CFG_SFC,
	CFG_MSC,
};

#define BLSWAP32(val)													\
	((uint32_t)((((uint32_t)(val) & (uint32_t)0x000000ffU) << 24) |		\
		(((uint32_t)(val) & (uint32_t)0x0000ff00U) <<	8) |	\
		(((uint32_t)(val) & (uint32_t)0x00ff0000U) >>	8) |	\
		(((uint32_t)(val) & (uint32_t)0xff000000U) >> 24)))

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

	/* 从SPL的ENV参数中获取SPL的长度 */
	if (p32[spl_env_index] != *(unsigned int *)valid_id)
		return spl_len;

	env_len = p32[spl_env_index + 1];
	if(env_len) {
		spl_len = env_len;
	}

	return spl_len;
}


static void show_hex(unsigned char *buf, int len)
{
	int i;
	for(i = 0; i < len; i++) {
		if( i != 0 && i % 4 == 0 )
			printf("\n");
		printf("%02x", buf[i]);
	}
	printf("\n=========================\n");
}

static int get_uboot_mod_n(uint8_t *buf, int uLen, uint8_t *mod, int mLen)
{

	if(mLen == 256)
		memcpy(mod, buf + RSA_SIGN_OFFSET + 256, mLen);
	else
		memcpy(mod, buf + RSA_KEY_OFFSET, mLen);
	return 0;
}

static int get_uboot_spl_signature(uint8_t *buf, int uLen, uint8_t *signature, int sLen)
{
	memcpy(signature, buf + RSA_SIGN_OFFSET, sLen);
	return 0;
}

static void useage(char *bin)
{
	printf("%s file_name=[file_path] rsa_len=[len] cfg_type=[type]\n", bin);
}

int main(int argc, char *argv[])
{

	if(argc < 4) {
		useage(argv[0]);
		return -1;
	}

	char *file_path = argv[1];
	char *keylen = argv[2];
	char *flash_type = argv[3];

	int rsa_len = 0;

	if (strcmp(keylen, "2048") == 0) {
		rsa_len = 256;
	} else if (strcmp(keylen, "3072") == 0) {
		rsa_len = 384;
	} else if (strcmp(keylen, "4096") == 0) {
		rsa_len = 512;
	} else {
		printf("Invalid key length: %s\n", keylen);
		return -1;
	}

	int cfg_type = 0;
	if (strcmp(flash_type, "sfc") == 0) {
		cfg_type = CFG_SFC;
	} else if (strcmp(flash_type, "msc") == 0) {
		cfg_type = CFG_MSC;
	} else {
		printf("Invalid cfg type: %s\n", flash_type);
		return -1;
	}

	FILE *in_file = fopen(file_path, "rb");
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

	unsigned int spllen = get_spl_size(file_buf, cfg_type);
	if(spllen < 0) {
		printf("spllen error: %d\n", spllen);
		return -1;
	}
	printf("spllen = %d (0x%x)\n",spllen, spllen);

	unsigned int spl_bin_len = spllen - SPL_HEAD_TOTAL_SIZE;
	uint8_t *spl_buf = (uint8_t *)malloc(spl_bin_len);
	uint8_t *spl_sha = (uint8_t *)malloc(SHA256_DIGEST_LENGTH);

	memset(spl_buf, 0, spl_bin_len);
	memset(spl_sha, 0, SHA256_DIGEST_LENGTH);
	memcpy(spl_buf, file_buf + SPL_BIN_OFFSET, spl_bin_len);

	//get spl sha
	int shalen = get_sha256(spl_buf, spl_bin_len, spl_sha, SHA256_DIGEST_LENGTH);
	if(shalen < 0) {
		printf("error, %s, %d\n", __FUNCTION__, __LINE__);
		return -1;
	}

	// get mod n
	uint8_t mod_n[512] = {0};
	if(get_uboot_mod_n(file_buf, 0, mod_n, rsa_len) < 0) {
		printf("get uboot mod n error\n");
		exit(-1);
	}
	// get signature
	uint8_t signature[512] = {0};
	if(get_uboot_spl_signature(file_buf, 0, signature, rsa_len) < 0) {
		printf("get uboot signature error\n");
		exit(-1);
	}

	uint32_t e = 0x10001;

	uint32_t out[128] = {0};
	cache_init();

	printf("rsa e: %d\n", e);
	f_rsa_public_decrypt(out, (bn_t *)signature, rsa_len/4, (bn_t *)mod_n, (bn_t *)&e, rsa_len/4);

	uint32_t tmp[128] = {0};
	memcpy(tmp, out, rsa_len);

	int j = 0;
	for(j = 0; j < rsa_len/4; j++ ) {
		tmp[j] = BLSWAP32(out[j]);
	}

	struct Pss_Info_t pssInfo = {
		.mHash = (char *)spl_sha,
		.lenHash = 32,
		.em = (char *)tmp,
		.lenEm = rsa_len,
		.sha256 = SHA256,
	};

	printf("pss_verify: \n");
	pss_verify(&pssInfo) == 0 ?\
			      printf("success\n") : printf("failed\n");

	return 0;
}
