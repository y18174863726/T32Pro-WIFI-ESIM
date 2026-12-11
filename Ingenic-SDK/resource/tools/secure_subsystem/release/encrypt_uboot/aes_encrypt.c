/*
 * Copyright (C) 2024, Ingenic Semiconductor Co.,Ltd.
 * Author: Keven <keven.ywhan@ingenic.com>
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <openssl/aes.h>
#include <openssl/err.h>

#define AES_BLOCK_SIZE          16  // AES block size is fixed at 16 bytes
#define SPL_HEADER_SIZE	        2048

#define AES_KEY_SIZE            32
#define AES_IV_SIZE             16
#define AES_KEY_OFFSET          (1536)
#define AES_IV_OFFSET           (AES_KEY_OFFSET + AES_KEY_SIZE)

#define SPL_SFC_CRC_OFFSET      9
#define SPL_SFC_LENGTH_OFFSET   12
#define SPL_MSC_CHECK_OFFSET    12
#define SPL_MSC_LENGTH_OFFSET   8

#define SPL_ENV_OFFSET          256


#define NEW_AES_KEY_FILE "./out/aes_key.bin"
#define NEW_AES_IV_FILE "./out/aes_iv.bin"

#define BLSWAP32(val)	\
	((uint32_t)((((uint32_t)(val) & (uint32_t)0x000000ffU) << 24) |	\
		(((uint32_t)(val) & (uint32_t)0x0000ff00U) <<	8) |	\
		(((uint32_t)(val) & (uint32_t)0x00ff0000U) >>	8) |	\
		(((uint32_t)(val) & (uint32_t)0xff000000U) >> 24)))
enum {
	CFG_SFC,
	CFG_MSC,
};

enum {
	AES_MODE_CBC,
	AES_MODE_ECB,
};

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
		printf("before spllen = %d (0x%x)\n",spl_len, spl_len);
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

void handle_errors() {
	ERR_print_errors_fp(stderr);
	abort();
}

const unsigned char crc7_syndrome_table[256] = {
	0x00, 0x09, 0x12, 0x1b, 0x24, 0x2d, 0x36, 0x3f,
	0x48, 0x41, 0x5a, 0x53, 0x6c, 0x65, 0x7e, 0x77,
	0x19, 0x10, 0x0b, 0x02, 0x3d, 0x34, 0x2f, 0x26,
	0x51, 0x58, 0x43, 0x4a, 0x75, 0x7c, 0x67, 0x6e,
	0x32, 0x3b, 0x20, 0x29, 0x16, 0x1f, 0x04, 0x0d,
	0x7a, 0x73, 0x68, 0x61, 0x5e, 0x57, 0x4c, 0x45,
	0x2b, 0x22, 0x39, 0x30, 0x0f, 0x06, 0x1d, 0x14,
	0x63, 0x6a, 0x71, 0x78, 0x47, 0x4e, 0x55, 0x5c,
	0x64, 0x6d, 0x76, 0x7f, 0x40, 0x49, 0x52, 0x5b,
	0x2c, 0x25, 0x3e, 0x37, 0x08, 0x01, 0x1a, 0x13,
	0x7d, 0x74, 0x6f, 0x66, 0x59, 0x50, 0x4b, 0x42,
	0x35, 0x3c, 0x27, 0x2e, 0x11, 0x18, 0x03, 0x0a,
	0x56, 0x5f, 0x44, 0x4d, 0x72, 0x7b, 0x60, 0x69,
	0x1e, 0x17, 0x0c, 0x05, 0x3a, 0x33, 0x28, 0x21,
	0x4f, 0x46, 0x5d, 0x54, 0x6b, 0x62, 0x79, 0x70,
	0x07, 0x0e, 0x15, 0x1c, 0x23, 0x2a, 0x31, 0x38,
	0x41, 0x48, 0x53, 0x5a, 0x65, 0x6c, 0x77, 0x7e,
	0x09, 0x00, 0x1b, 0x12, 0x2d, 0x24, 0x3f, 0x36,
	0x58, 0x51, 0x4a, 0x43, 0x7c, 0x75, 0x6e, 0x67,
	0x10, 0x19, 0x02, 0x0b, 0x34, 0x3d, 0x26, 0x2f,
	0x73, 0x7a, 0x61, 0x68, 0x57, 0x5e, 0x45, 0x4c,
	0x3b, 0x32, 0x29, 0x20, 0x1f, 0x16, 0x0d, 0x04,
	0x6a, 0x63, 0x78, 0x71, 0x4e, 0x47, 0x5c, 0x55,
	0x22, 0x2b, 0x30, 0x39, 0x06, 0x0f, 0x14, 0x1d,
	0x25, 0x2c, 0x37, 0x3e, 0x01, 0x08, 0x13, 0x1a,
	0x6d, 0x64, 0x7f, 0x76, 0x49, 0x40, 0x5b, 0x52,
	0x3c, 0x35, 0x2e, 0x27, 0x18, 0x11, 0x0a, 0x03,
	0x74, 0x7d, 0x66, 0x6f, 0x50, 0x59, 0x42, 0x4b,
	0x17, 0x1e, 0x05, 0x0c, 0x33, 0x3a, 0x21, 0x28,
	0x5f, 0x56, 0x4d, 0x44, 0x7b, 0x72, 0x69, 0x60,
	0x0e, 0x07, 0x1c, 0x15, 0x2a, 0x23, 0x38, 0x31,
	0x46, 0x4f, 0x54, 0x5d, 0x62, 0x6b, 0x70, 0x79
};

static inline unsigned char crc7_byte(unsigned char crc, unsigned char data)
{
	return crc7_syndrome_table[(crc << 1) ^ data];
}

unsigned char crc7(unsigned char crc, char *buffer, int len)
{
	while (len--)
		crc = crc7_byte(crc, *buffer++);
	return crc;
}

// Encryption function
int aes_encrypt_data(const unsigned char *plaintext, int plaintext_len,
		const unsigned char *key, int key_len,
		const unsigned char *iv, int mode,
		unsigned char *ciphertext)
{
	AES_KEY aes_key;
	unsigned char *padded_plaintext;

	// Initialize encryption key
	if (AES_set_encrypt_key(key, key_len, &aes_key) < 0) {
		fprintf(stderr, "Failed to set encryption key\n");
		return -1;
	}

	// Perform encryption based on mode
	if (mode == AES_MODE_ECB) {
		// ECB mode encryption (doesn't use IV)
		for (int i = 0; i < plaintext_len; i += AES_BLOCK_SIZE) {
			AES_ecb_encrypt(plaintext + i, ciphertext + i, &aes_key, AES_ENCRYPT);
		}
	} else if (mode == AES_MODE_CBC) {
		// CBC mode encryption (requires IV)
		AES_cbc_encrypt(plaintext, ciphertext, plaintext_len, &aes_key, (unsigned char *)iv, AES_ENCRYPT);
	} else {
		fprintf(stderr, "Unsupported encryption mode\n");
		return -1;
	}

	return plaintext_len;
}

void print_usage(const char *program_name) {
	fprintf(stderr, "Usage: %s [options]\n", program_name);
	fprintf(stderr, "Options:\n");
	fprintf(stderr, "  -mode <cbc|ecb>   Encryption mode, must be cbc or ecb\n");
	fprintf(stderr, "  -bits <128|256>   Key length, must be 128 or 256\n");
	fprintf(stderr, "  -key <file>       Encryption key file (16 bytes for 128-bit, 32 bytes for 256-bit)\n");
	fprintf(stderr, "  -iv <file>        Initialization vector file (16 bytes required for CBC mode)\n");
	fprintf(stderr, "  -in <file>        Input plaintext file\n");
	fprintf(stderr, "  -out <file>       Output ciphertext file\n");
	fprintf(stderr, "  -scram <0|1>      Key scram enable\n");
	fprintf(stderr, "  -cfg <sfc|msc>    Uboot cfg, sfc or msc\n");
	exit(EXIT_FAILURE);
}

int main(int argc, char *argv[])
{
	int mode = -1;          // AES_MODE_ECB or AES_MODE_CBC
	int key_len = 0;        // 128 or 256
	char *key_filename = NULL;
	char *iv_filename = NULL;
	char *in_filename = NULL;
	char *out_filename = NULL;
	unsigned char key_str[100];
	unsigned char iv_str[100];
	unsigned char key[AES_KEY_SIZE];
	unsigned char key_big_end[AES_KEY_SIZE];
	unsigned char iv[AES_IV_SIZE];
	unsigned char iv_big_end[AES_IV_SIZE];
	unsigned char aes_mode = 0;	//AES加密模式,0:AES128_CBC 1:AES256_CBC 2:AES128_ECB 3:AES256_ECB:
	unsigned char aes_key_scram_en = 0;	//加扰使能
	int cfg_type = 0;
	char buffer[2];
	int i;

	memset(key_str, 0x00, sizeof(key_str));
	memset(iv_str, 0x00, sizeof(iv_str));
	memset(key, 0x00, sizeof(key));
	memset(iv, 0x00, sizeof(iv));
	memset(key_big_end, 0x00, sizeof(key_big_end));
	memset(iv_big_end, 0x00, sizeof(iv_big_end));

	// Initialize OpenSSL (compatible with newer versions)
	OPENSSL_init_crypto(OPENSSL_INIT_LOAD_CRYPTO_STRINGS | OPENSSL_INIT_ADD_ALL_CIPHERS, NULL);

	// Parse command line arguments
	for (int i = 1; i < argc; i += 2) {
		if (i + 1 >= argc) {
			fprintf(stderr, "Missing parameter value: %s\n", argv[i]);
			print_usage(argv[0]);
		}

		if (strcmp(argv[i], "-mode") == 0) {
			if (strcmp(argv[i+1], "cbc") == 0) {
				mode = AES_MODE_CBC;
			} else if (strcmp(argv[i+1], "ecb") == 0) {
				mode = AES_MODE_ECB;
			} else {
				fprintf(stderr, "Invalid mode: %s\n", argv[i+1]);
				print_usage(argv[0]);
			}
		} else if (strcmp(argv[i], "-bits") == 0) {
			if (strcmp(argv[i+1], "128") == 0) {
				key_len = 128;
			} else if (strcmp(argv[i+1], "256") == 0) {
				key_len = 256;
			} else {
				fprintf(stderr, "Invalid key length: %s\n", argv[i+1]);
				print_usage(argv[0]);
			}
		} else if (strcmp(argv[i], "-scram") == 0) {
			if (strcmp(argv[i+1], "1") == 0) {
				aes_key_scram_en = 1;
			} else {
				aes_key_scram_en = 0;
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
		} else if (strcmp(argv[i], "-key") == 0) {
			key_filename = argv[i+1];
		} else if (strcmp(argv[i], "-iv") == 0) {
			iv_filename = argv[i+1];
		} else if (strcmp(argv[i], "-in") == 0) {
			in_filename = argv[i+1];
		} else if (strcmp(argv[i], "-out") == 0) {
			out_filename = argv[i+1];
		} else {
			fprintf(stderr, "Invalid option: %s\n", argv[i]);
			print_usage(argv[0]);
		}
	}

	// Verify required parameters
	if (mode == -1 || key_len == 0 || !key_filename || !iv_filename || !in_filename || !out_filename) {
		fprintf(stderr, "Missing required parameters\n");
		print_usage(argv[0]);
	}

	// Verify IV is provided for CBC mode
	if (mode == AES_MODE_CBC && !iv_filename) {
		fprintf(stderr, "Initialization vector (-iv) is required for CBC mode\n");
		print_usage(argv[0]);
	}

	if(mode == AES_MODE_CBC) {
		if(key_len == 128)
			aes_mode = 0;
		else if(key_len == 256)
			aes_mode = 1;
	} else if(mode == AES_MODE_ECB) {
		if(key_len == 128)
			aes_mode = 2;
		else if(key_len == 256)
			aes_mode = 3;
	}

	//读取密钥文件
	FILE *key_file = fopen(key_filename, "r");
	if (!key_file) {
		perror("failed to open key file");
		exit(EXIT_FAILURE);
	}
	fgets(key_str, sizeof(key_str), key_file);
	fclose(key_file);

	for(i = 0 ; i < key_len / 8; i++) {
		memcpy(buffer, &key_str[i*2], 2);
		key[i] = strtoul(buffer, NULL, 16);
	}

	/* 转成word大小端 */
	memcpy(key_big_end, key, sizeof(key_big_end));
	uint32_t *key_32 = (uint32_t *)key_big_end;
	for (i = 0; i < key_len / 32; i++) {
		key_32[i] = BLSWAP32(key_32[i]);
	}

	printf("AES KEY :\n");
	for(i = 0 ; i < key_len / 32; i++) {
		printf("0x%08x, ", key_32[i]);
	}
	printf("\n");

	if(mode == AES_MODE_CBC) {
		//读取IV文件
		FILE *iv_file = fopen(iv_filename, "r");
		if (!iv_file) {
			perror("failed to open iv file");
			exit(EXIT_FAILURE);
		}
		fgets(iv_str, sizeof(iv_str), iv_file);
		fclose(iv_file);

		for(i = 0 ; i < AES_IV_SIZE; i++) {
			memcpy(buffer, &iv_str[i*2], 2);
			iv[i] = strtoul(buffer, NULL, 16);
		}

		/* 转成word大小端 */
		memcpy(iv_big_end, iv, sizeof(iv_big_end));
		uint32_t *iv_32 = (uint32_t *)iv_big_end;
		for (i = 0; i < AES_IV_SIZE / 4; i++) {
			iv_32[i] = BLSWAP32(iv_32[i]);
		}

		printf("AES IV :\n");
		for(i = 0 ; i < AES_IV_SIZE/4; i++) {
			printf("0x%08x, ", iv_32[i]);
		}
		printf("\n");
	}

	// Open input and output files
	FILE *in_file = fopen(in_filename, "rb");
	FILE *out_file = fopen(out_filename, "wb");
	if (!in_file) {
		perror("Failed to open input file");
		exit(EXIT_FAILURE);
	}
	if (!out_file) {
		perror("Failed to open output file");
		fclose(in_file);
		exit(EXIT_FAILURE);
	}

	fseek(in_file, 0, SEEK_END);
	int in_file_len = ftell(in_file);

	unsigned char *file_data = malloc(in_file_len);
	if (!file_data) {
		fprintf(stderr, "Memory allocation failed\n");
		fclose(in_file);
		fclose(out_file);
		exit(EXIT_FAILURE);
	}

	fseek(in_file, 0, SEEK_SET);
	size_t bytes_read = fread(file_data, 1, in_file_len, in_file);
	if (bytes_read != in_file_len) {
		printf("File size is less than %d bytes, no encryption performed\n", in_file_len);
		fclose(in_file);
		fclose(out_file);
		return 0;
	}

	int spl_len = 0;
	spl_len = get_spl_size(file_data, cfg_type);
	if (spl_len <= 0 || spl_len > 128*1024) {
		printf("SPL Size Invalid (%d)\n", spl_len);
		fclose(in_file);
		fclose(out_file);
		return 0;
	}
	printf("spl_len = %d (0x%x)\n",spl_len, spl_len);
	unsigned char *p8 = file_data;
	p8[16] = aes_mode;  //aes 的工作模式
	p8[17] = 0;
	p8[18] = 0;

	if(mode == AES_MODE_CBC)
		memcpy(file_data + AES_IV_OFFSET, iv_big_end, sizeof(iv_big_end));
	fwrite(file_data, 1, bytes_read, out_file);
	free(file_data);

	// Allocate memory for remaining data
	int remaining_len = spl_len - SPL_HEADER_SIZE;
	unsigned char *plaintext = malloc(remaining_len);
	if (!plaintext) {
		fprintf(stderr, "Memory allocation failed\n");
		fclose(in_file);
		fclose(out_file);
		exit(EXIT_FAILURE);
	}

	// Read remaining data
	fseek(in_file, SPL_HEADER_SIZE, SEEK_SET);
	if (fread(plaintext, 1, remaining_len, in_file) != (size_t)remaining_len) {
		perror("Failed to read file");
		free(plaintext);
		fclose(in_file);
		fclose(out_file);
		exit(EXIT_FAILURE);
	}
	fclose(in_file);

	// Allocate ciphertext buffer
	int ciphertext_len = remaining_len;
	unsigned char *ciphertext = malloc(ciphertext_len);
	if (!ciphertext) {
		fprintf(stderr, "Memory allocation failed\n");
		free(plaintext);
		fclose(out_file);
		exit(EXIT_FAILURE);
	}

	// Perform encryption on data beyond first 2048 bytes
	ciphertext_len = aes_encrypt_data(plaintext, remaining_len,
			key, key_len,
			iv, mode,
			ciphertext);

	if (ciphertext_len < 0) {
		fprintf(stderr, "Encryption failed\n");
		free(plaintext);
		free(ciphertext);
		fclose(out_file);
		exit(EXIT_FAILURE);
	}

	// Write encrypted data to output file
	fseek(out_file, SPL_HEADER_SIZE, SEEK_SET);
	if (fwrite(ciphertext, 1, ciphertext_len, out_file) != (size_t)ciphertext_len) {
		perror("Failed to write to file");
		fclose(out_file);
		free(plaintext);
		free(ciphertext);
		exit(EXIT_FAILURE);
	}

	if(cfg_type == CFG_SFC) {
		unsigned char crc = 0;
		crc = crc7(0, (char *)ciphertext, ciphertext_len);
		fseek(out_file, SPL_SFC_CRC_OFFSET, SEEK_SET);
		if(fwrite(&crc, 1, 1, out_file) != 1) {
			perror("Failed to write crc to file");
			fclose(out_file);
			free(plaintext);
			free(ciphertext);
			exit(EXIT_FAILURE);

		}
		printf("encrypted spl crc = 0x%x\n",crc);
		printf("encrypted spl len = %d (0x%x)\n", ciphertext_len + SPL_HEADER_SIZE,ciphertext_len + SPL_HEADER_SIZE);
	} else if(cfg_type == CFG_MSC) {
		unsigned int check = 0;
		unsigned int *data32 = (unsigned int *)ciphertext;

		for(i = 0; i < ciphertext_len/4; i++ )
			check += data32[i];

		fseek(out_file, SPL_MSC_CHECK_OFFSET, SEEK_SET);
		if(fwrite(&check, 1, 4, out_file) != 4) {
			perror("Failed to write check to file");
			fclose(out_file);
			free(plaintext);
			free(ciphertext);
			exit(EXIT_FAILURE);

		}
		printf("encrypted spl check = 0x%x\n",check);
		printf("encrypted spl len = %d\n", ciphertext_len + SPL_HEADER_SIZE);
	}


	printf("Processing successful:\n");
	printf("  - Encrypted %d bytes -> %d bytes ciphertext\n", remaining_len, ciphertext_len);

	FILE *new_aes_key_file = fopen(NEW_AES_KEY_FILE, "w+");
	if (!new_aes_key_file) {
		perror("Failed to open input file");
		exit(EXIT_FAILURE);
	}
	fwrite(key_big_end, key_len/8, 1, new_aes_key_file);
	fclose(new_aes_key_file);

	if(mode == AES_MODE_CBC) {
		FILE *new_aes_iv_file = fopen(NEW_AES_IV_FILE, "w+");
		if (!new_aes_iv_file) {
			perror("Failed to open input file");
			exit(EXIT_FAILURE);
		}
		fwrite(iv_big_end, AES_IV_SIZE, 1, new_aes_iv_file);
		fclose(new_aes_iv_file);
	}

	// Clean up resources
	fclose(out_file);
	free(plaintext);
	free(ciphertext);

	return 0;
}
