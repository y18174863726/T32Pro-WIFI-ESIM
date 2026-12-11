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

	/* 从SPL的ENV参数中获取SPL的长度 */
	if (p32[spl_env_index] != *(unsigned int *)valid_id)
		return spl_len;

	env_len = p32[spl_env_index + 1];
	if(env_len) {

		spl_len = env_len;
	}

	return spl_len;
}

// Decryption function
int aes_decrypt_data(const unsigned char *ciphertext, int ciphertext_len,
		const unsigned char *key, int key_len,
		const unsigned char *iv, int mode,
		unsigned char *plaintext)
{
	AES_KEY aes_key;
	unsigned char *decrypted_data;

	// Allocate memory for decrypted data (same length as ciphertext for block cipher)
	decrypted_data = malloc(ciphertext_len);
	if (!decrypted_data) {
		fprintf(stderr, "Memory allocation failed\n");
		return -1;
	}

	// Initialize decryption key
	if (AES_set_decrypt_key(key, key_len, &aes_key) < 0) {
		fprintf(stderr, "Failed to set decryption key\n");
		free(decrypted_data);
		return -1;
	}

	// Perform decryption based on mode
	if (mode == AES_MODE_ECB) {
		// ECB mode decryption (doesn't use IV)
		for (int i = 0; i < ciphertext_len; i += AES_BLOCK_SIZE) {
			AES_ecb_encrypt(ciphertext + i, decrypted_data + i, &aes_key, AES_DECRYPT);
		}
	} else if (mode == AES_MODE_CBC) {
		// CBC mode decryption (requires IV)
		AES_cbc_encrypt(ciphertext, decrypted_data, ciphertext_len, &aes_key, (unsigned char *)iv, AES_DECRYPT);
	} else {
		fprintf(stderr, "Unsupported decryption mode\n");
		free(decrypted_data);
		return -1;
	}
	memcpy(plaintext, decrypted_data, ciphertext_len);

	free(decrypted_data);

	return ciphertext_len;
}

void print_usage(const char *program_name) {
	fprintf(stderr, "Usage: %s [options]\n", program_name);
	fprintf(stderr, "Options:\n");
	fprintf(stderr, "  -mode <cbc|ecb>   Decryption mode, must be cbc or ecb\n");
	fprintf(stderr, "  -bits <128|256>   Key length, must be 128 or 256\n");
	fprintf(stderr, "  -key <file>       Encryption key file (16 bytes for 128-bit, 32 bytes for 256-bit)\n");
	fprintf(stderr, "  -iv <file>        Initialization vector file (16 bytes required for CBC mode)\n");
	fprintf(stderr, "  -in <file>        Input ciphertext file\n");
	fprintf(stderr, "  -out <file>       Output plaintext file\n");
	fprintf(stderr, "  -cfg <sfc|msc>    Uboot cfg, sfc or msc\n");
	exit(EXIT_FAILURE);
}

int main(int argc, char *argv[]) {
	int mode = -1;          // AES_MODE_ECB or AES_MODE_CBC
	int key_len = 0;        // 128 or 256
	char *key_filename = NULL;
	char *iv_filename = NULL;
	char *in_filename = NULL;
	char *out_filename = NULL;
	unsigned char key_str[100];
	unsigned char iv_str[100];
	unsigned char key[AES_KEY_SIZE];
	unsigned char iv[AES_IV_SIZE];
	int cfg_type = 0;
	char buffer[2];
	int i;

	memset(key_str, 0x00, sizeof(key_str));
	memset(iv_str, 0x00, sizeof(iv_str));
	memset(key, 0x00, sizeof(key));
	memset(iv, 0x00, sizeof(iv));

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
	}

	// Read input (ciphertext) file
	FILE *in_file = fopen(in_filename, "rb");
	FILE *out_file = fopen(out_filename, "wb");
	if (!in_file) {
		perror("Failed to open input file");
		exit(EXIT_FAILURE);
	}
	if (!out_file) {
		perror("Failed to open output file");
		fclose(in_file);
		fclose(out_file);
		exit(EXIT_FAILURE);
	}

	fseek(in_file, 0, SEEK_END);
	int in_file_len = ftell(in_file);
	fseek(in_file, 0, SEEK_SET);

	unsigned char *file_data = malloc(in_file_len);
	if (!file_data) {
		fprintf(stderr, "Memory allocation failed\n");
		fclose(in_file);
		fclose(out_file);
		exit(EXIT_FAILURE);
	}

	size_t bytes_read = fread(file_data, 1, in_file_len, in_file);
	if (bytes_read != in_file_len) {
		printf("File size is less than %d bytes, no encryption performed\n", in_file_len);
		fclose(in_file);
		fclose(out_file);
		free(file_data);
		return 0;
	}
	fwrite(file_data, 1, bytes_read, out_file);

	unsigned int spl_len = 0;
	spl_len = get_spl_size(file_data, cfg_type);
	if (spl_len <= 0 || spl_len > 128*1024 || (spl_len & 63)) {
		printf("SPL size Invalid (%d)\n", spl_len);
		fclose(in_file);
		fclose(out_file);
		return 0;
	}
	printf("spl_len = %d (0x%x)\n",spl_len, spl_len);
	free(file_data);

	// Allocate memory and read file content
	int ciphertext_len = spl_len - SPL_HEADER_SIZE;
	unsigned char *ciphertext = malloc(ciphertext_len);
	if (!ciphertext) {
		fprintf(stderr, "Memory allocation failed\n");
		fclose(in_file);
		fclose(out_file);
		exit(EXIT_FAILURE);
	}

	fseek(in_file, SPL_HEADER_SIZE, SEEK_SET);
	if (fread(ciphertext, 1, ciphertext_len, in_file) != (size_t)ciphertext_len) {
		perror("Failed to read file");
		free(ciphertext);
		fclose(in_file);
		fclose(out_file);
		free(ciphertext);
		exit(EXIT_FAILURE);
	}
	fclose(in_file);

	// Perform decryption
	unsigned char *plaintext = malloc(ciphertext_len);
	int plaintext_len = aes_decrypt_data(ciphertext, ciphertext_len,
			key, key_len,
			iv, mode,
			plaintext);

	if (plaintext_len < 0) {
		fprintf(stderr, "Decryption failed or invalid padding\n");
		free(ciphertext);
		exit(EXIT_FAILURE);
	}

	fseek(out_file, SPL_HEADER_SIZE, SEEK_SET);
	if (fwrite(plaintext, 1, plaintext_len, out_file) != (size_t)plaintext_len) {
		perror("Failed to write to file");
		fclose(out_file);
		free(ciphertext);
		free(plaintext);
		exit(EXIT_FAILURE);
	}

	printf("Decryption successful: %d bytes ciphertext -> %d bytes plaintext\n",
			(int)ciphertext_len, plaintext_len);

	// Clean up resources
	fclose(out_file);
	free(ciphertext);
	free(plaintext);

	return 0;
}
