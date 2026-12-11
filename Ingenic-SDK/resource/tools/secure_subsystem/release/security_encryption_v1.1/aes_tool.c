/*********************************************************
 * File Name   : aes_tool.c
 * Author      : zshi
 * Mail        : curry.zshi@ingenic.com
 * Created Time: 2026-01-06 10:05
 ********************************************************/

/*
 * aes_tool.c - AES encryption tool (supports two modes: full encryption and uboot mode)
 * Compile: gcc -o aes_tool aes_tool.c -lcrypto -Wall
 *
 * Two modes:
 *  1) Full encryption mode (mode=0): Dynamic 16-byte alignment padding, first 4 bytes for aligned size + 16-byte IV (for AES decryption)
 *  2) Uboot mode (mode=1): SPL not encrypted, remaining part encrypted with padding (dynamic 16-byte alignment + 4-byte header + 16-byte IV)
 *
 * Output file structure:
 *  - Full encryption mode: [4-byte size header] [16-byte IV] [encrypted data (16-byte aligned)]
 *  - Uboot mode: [SPL part (not encrypted)] [4-byte size header] [16-byte IV] [encrypted data (16-byte aligned)]
 *
 * Supported key lengths:
 *  - 128-bit key: 32 hexadecimal characters
 *  - 256-bit key: 64 hexadecimal characters
 *
 * Usage:
 *  Full encryption mode: ./aes_tool <mode> ecb <key> <input_file> <output_file>
 *                      ./aes_tool <mode> cbc <key> <IV> <input_file> <output_file>
 *
 *  Uboot mode: ./aes_tool <mode> ecb <key> <input_file> <output_file> <SPL_size_KB>
 *              ./aes_tool <mode> cbc <key> <IV> <input_file> <output_file> <SPL_size_KB>
 *
 * Mode parameters:
 *   0: Full encryption mode (dynamic padding + 4-byte header + 16-byte IV)
 *   1: Uboot mode (SPL not encrypted, remaining part dynamic 16-byte aligned encryption + 4-byte header + 16-byte IV)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <openssl/aes.h>

#define BUFFER_SIZE  (16 * 1024)  // 16KB buffer
#define AES_BLOCK_SIZE 16
#define FILL_BYTE 0xFF  // Padding byte

// Help information
void print_help(const char *program_name)
{
	printf("AES file encryption tool (supports 128-bit and 256-bit keys)\n\n");
	printf("Two modes:\n");
	printf("1) Full encryption mode (mode=0): Dynamic 16-byte alignment padding, first 4 bytes for aligned size + 16-byte IV\n");
	printf("2) Uboot mode (mode=1): SPL not encrypted, remaining part dynamic 16-byte aligned encryption + 4-byte header + 16-byte IV\n\n");

	printf("Output file structure:\n");
	printf("  - Full encryption mode: [4-byte size header] [16-byte IV] [encrypted data (16-byte aligned)]\n");
	printf("  - Uboot mode: [SPL part (not encrypted)] [4-byte size header] [16-byte IV] [encrypted data (16-byte aligned)]\n\n");

	printf("Supported key lengths:\n");
	printf("  - 128-bit key: 32 hexadecimal characters\n");
	printf("  - 256-bit key: 64 hexadecimal characters\n\n");

	printf("Usage:\n");
	printf("  Full encryption mode:\n");
	printf("    %s 0 ecb <key> <input_file> <output_file>\n", program_name);
	printf("    %s 0 cbc <key> <IV> <input_file> <output_file>\n", program_name);
	printf("\n");
	printf("  Uboot mode:\n");
	printf("    %s 1 ecb <key> <input_file> <output_file> <SPL_size_KB>\n", program_name);
	printf("    %s 1 cbc <key> <IV> <input_file> <output_file> <SPL_size_KB>\n", program_name);
	printf("\n");
	printf("Parameters:\n");
	printf("  0: Full encryption mode, 1: Uboot mode\n");
	printf("  ecb/cbc: Encryption mode\n");
	printf("  Key: 32 or 64 hexadecimal characters (128-bit or 256-bit)\n");
	printf("  IV: 32 hexadecimal characters (CBC mode only)\n");
	printf("  SPL size: Required for uboot mode, SPL part not encrypted (unit: KB)\n");
}

// Determine key length and set AES key
int set_aes_key(const unsigned char *key_data, size_t key_len, AES_KEY *aes_key)
{
	if (key_len == 16) {  // 128-bit key
		AES_set_encrypt_key(key_data, 128, aes_key);
		return 128;
	} else if (key_len == 32) {  // 256-bit key
		AES_set_encrypt_key(key_data, 256, aes_key);
		return 256;
	} else {
		printf("Error: Unsupported key length %zu bytes\n", key_len);
		printf("Supported key lengths: 16 bytes(128-bit) or 32 bytes(256-bit)\n");
		return -1;
	}
}

// Convert hexadecimal string to byte array
int hex_to_bytes(const char *hex_str, unsigned char *bytes, size_t max_bytes_len)
{
	size_t hex_len = strlen(hex_str);

	// Check if hexadecimal string length is valid
	if (hex_len % 2 != 0) {
		printf("Error: Key length must be even number of hexadecimal characters\n");
		return -1;
	}

	size_t bytes_len = hex_len / 2;

	// Check if exceeds maximum length
	if (bytes_len > max_bytes_len) {
		printf("Error: Key too long, maximum supported %zu bytes\n", max_bytes_len);
		return -1;
	}

	// Only support 128-bit(32 chars) or 256-bit(64 chars)
	if (bytes_len != 16 && bytes_len != 32) {
		printf("Error: Key length must be 16 bytes(128-bit) or 32 bytes(256-bit), current %zu bytes\n", bytes_len);
		return -1;
	}

	for (size_t i = 0; i < bytes_len; i++) {
		if (sscanf(hex_str + i * 2, "%2hhx", &bytes[i]) != 1) {
			printf("Error: Invalid hexadecimal character\n");
			return -1;
		}
	}

	return bytes_len;  // Return actual byte count
}

// Convert each 32-bit word in buffer from little-endian to big-endian
void swap_buffer_to_big_endian(unsigned char *buffer, size_t size)
{
	for (size_t i = 0; i + 3 < size; i += 4) {
		unsigned char temp = buffer[i];
		buffer[i] = buffer[i + 3];
		buffer[i + 3] = temp;

		temp = buffer[i + 1];
		buffer[i + 1] = buffer[i + 2];
		buffer[i + 2] = temp;
	}
}

// ============== Full encryption mode: Dynamic 16-byte alignment padding, first 4 bytes for aligned size + 16-byte IV ==============
int aes_ecb_encrypt_uimage(const unsigned char *key, size_t key_len,
		const char *input_file,
		const char *output_file)
{
	FILE *in_fp, *out_fp;
	unsigned char in_buf[BUFFER_SIZE];
	unsigned char out_buf[BUFFER_SIZE];
	unsigned char size_header[4];  // 4-byte header, stores 16-byte aligned size
	AES_KEY aes_key;
	size_t total_read = 0;
	long file_size;

	// For calculating dynamic padding
	size_t encrypted_data_size;  // 16-byte aligned encrypted data size
	size_t padded_file_size;
	size_t remainder;

	in_fp = fopen(input_file, "rb");
	if (!in_fp) {
		printf("Error: Cannot open file\n");
		return -1;
	}

	fseek(in_fp, 0, SEEK_END);
	file_size = ftell(in_fp);
	fseek(in_fp, 0, SEEK_SET);

	// Set AES key
	if (set_aes_key(key, key_len, &aes_key) < 0) {
		fclose(in_fp);
		return -1;
	}

	// Calculate dynamically padded size (16-byte aligned)
	remainder = file_size % AES_BLOCK_SIZE;
	if (remainder == 0) {
		padded_file_size = file_size;  // Already 16-byte aligned
	} else {
		padded_file_size = file_size + (AES_BLOCK_SIZE - remainder);
	}

	encrypted_data_size = padded_file_size;  // Encrypted data size (after 16-byte alignment)

	// Calculate total output size (4-byte header + 16-byte IV + encrypted data)
	size_t total_output_size = 4 + 16 + encrypted_data_size;

	out_fp = fopen(output_file, "wb");
	if (!out_fp) {
		printf("Error: Cannot create output file\n");
		fclose(in_fp);
		return -1;
	}

	// 1. Write 4-byte header (16-byte aligned encrypted data size)
	size_header[0] = (encrypted_data_size >> 24) & 0xFF;
	size_header[1] = (encrypted_data_size >> 16) & 0xFF;
	size_header[2] = (encrypted_data_size >> 8) & 0xFF;
	size_header[3] = encrypted_data_size & 0xFF;

	fwrite(size_header, 1, 4, out_fp);
	total_read += 4;

	// 2. Write 16-byte IV (for ECB mode, IV is all zeros)
	unsigned char iv_zero[16] = {0};
	fwrite(iv_zero, 1, 16, out_fp);
	total_read += 16;

	// 3. Process file data (dynamic 16-byte alignment padding)
	size_t file_data_read = 0;
	while (file_data_read < encrypted_data_size) {
		size_t bytes_to_read = BUFFER_SIZE;
		if (file_data_read + bytes_to_read > encrypted_data_size) {
			bytes_to_read = encrypted_data_size - file_data_read;
		}

		// Check if this is the last block
		int is_last_block = (file_data_read + bytes_to_read >= encrypted_data_size);

		// Read from file
		size_t bytes_from_file = 0;
		if (file_data_read < file_size) {
			size_t remaining_in_file = file_size - file_data_read;
			size_t read_now = (bytes_to_read < remaining_in_file) ? 
				bytes_to_read : remaining_in_file;
			bytes_from_file = fread(in_buf, 1, read_now, in_fp);

			// If file data is insufficient and this is the last block, pad with 0xFF to 16-byte alignment
			if (bytes_from_file < bytes_to_read && is_last_block) {
				memset(in_buf + bytes_from_file, FILL_BYTE, bytes_to_read - bytes_from_file);
			} else if (bytes_from_file < bytes_to_read) {
				// If not the last block but insufficient read, might be end of file
				memset(in_buf + bytes_from_file, FILL_BYTE, bytes_to_read - bytes_from_file);
			}
		} else {
			// File already read completely (should not happen, as encrypted_data_size is based on file_size)
			memset(in_buf, FILL_BYTE, bytes_to_read);
		}

		size_t blocks = bytes_to_read / AES_BLOCK_SIZE;
		for (size_t i = 0; i < blocks; i++) {
			AES_encrypt(in_buf + i * AES_BLOCK_SIZE, 
					out_buf + i * AES_BLOCK_SIZE, 
					&aes_key);
		}

		swap_buffer_to_big_endian(out_buf, bytes_to_read);

		fwrite(out_buf, 1, bytes_to_read, out_fp);
		file_data_read += bytes_to_read;
		total_read += bytes_to_read;
	}

	printf("Input size: %ld bytes\n", file_size);
	printf("Output size: %zu bytes\n", total_output_size);
	printf("pass\n");

	fclose(in_fp);
	fclose(out_fp);

	return 0;
}

// CBC mode uImage
int aes_cbc_encrypt_uimage(const unsigned char *key, size_t key_len,
		const unsigned char *iv,
		const char *input_file,
		const char *output_file)
{
	FILE *in_fp, *out_fp;
	unsigned char in_buf[BUFFER_SIZE];
	unsigned char out_buf[BUFFER_SIZE];
	unsigned char size_header[4];  // 4-byte header, stores 16-byte aligned size
	AES_KEY aes_key;
	unsigned char iv_copy[AES_BLOCK_SIZE];
	size_t total_read = 0;
	long file_size;

	// For calculating dynamic padding
	size_t encrypted_data_size;  // 16-byte aligned encrypted data size
	size_t padded_file_size;
	size_t remainder;

	in_fp = fopen(input_file, "rb");
	if (!in_fp) {
		printf("Error: Cannot open file\n");
		return -1;
	}

	fseek(in_fp, 0, SEEK_END);
	file_size = ftell(in_fp);
	fseek(in_fp, 0, SEEK_SET);

	// Set AES key
	if (set_aes_key(key, key_len, &aes_key) < 0) {
		fclose(in_fp);
		return -1;
	}

	// Calculate dynamically padded size (16-byte aligned)
	remainder = file_size % AES_BLOCK_SIZE;
	if (remainder == 0) {
		padded_file_size = file_size;  // Already 16-byte aligned
	} else {
		padded_file_size = file_size + (AES_BLOCK_SIZE - remainder);
	}

	encrypted_data_size = padded_file_size;  // Encrypted data size (after 16-byte alignment)

	// Calculate total output size (4-byte header + 16-byte IV + encrypted data)
	size_t total_output_size = 4 + 16 + encrypted_data_size;

	out_fp = fopen(output_file, "wb");
	if (!out_fp) {
		printf("Error: Cannot create output file\n");
		fclose(in_fp);
		return -1;
	}

	// 1. Write 4-byte header (16-byte aligned encrypted data size)
	size_header[0] = (encrypted_data_size >> 24) & 0xFF;
	size_header[1] = (encrypted_data_size >> 16) & 0xFF;
	size_header[2] = (encrypted_data_size >> 8) & 0xFF;
	size_header[3] = encrypted_data_size & 0xFF;

	fwrite(size_header, 1, 4, out_fp);
	total_read += 4;

	// 2. Write 16-byte IV
	fwrite(iv, 1, 16, out_fp);
	total_read += 16;

	memcpy(iv_copy, iv, AES_BLOCK_SIZE);

	// 3. Process file data (dynamic 16-byte alignment padding)
	size_t file_data_read = 0;
	while (file_data_read < encrypted_data_size) {
		size_t bytes_to_read = BUFFER_SIZE;
		if (file_data_read + bytes_to_read > encrypted_data_size) {
			bytes_to_read = encrypted_data_size - file_data_read;
		}

		// Check if this is the last block
		int is_last_block = (file_data_read + bytes_to_read >= encrypted_data_size);

		// Read from file
		size_t bytes_from_file = 0;
		if (file_data_read < file_size) {
			size_t remaining_in_file = file_size - file_data_read;
			size_t read_now = (bytes_to_read < remaining_in_file) ? 
				bytes_to_read : remaining_in_file;
			bytes_from_file = fread(in_buf, 1, read_now, in_fp);

			// If file data is insufficient and this is the last block, pad with 0xFF to 16-byte alignment
			if (bytes_from_file < bytes_to_read && is_last_block) {
				memset(in_buf + bytes_from_file, FILL_BYTE, bytes_to_read - bytes_from_file);
			} else if (bytes_from_file < bytes_to_read) {
				// If not the last block but insufficient read, might be end of file
				memset(in_buf + bytes_from_file, FILL_BYTE, bytes_to_read - bytes_from_file);
			}
		} else {
			// File already read completely (should not happen, as encrypted_data_size is based on file_size)
			memset(in_buf, FILL_BYTE, bytes_to_read);
		}

		AES_cbc_encrypt(in_buf, out_buf, bytes_to_read, &aes_key, iv_copy, AES_ENCRYPT);
		swap_buffer_to_big_endian(out_buf, bytes_to_read);

		fwrite(out_buf, 1, bytes_to_read, out_fp);
		file_data_read += bytes_to_read;
		total_read += bytes_to_read;
	}

	printf("Input size: %ld bytes\n", file_size);
	printf("Output size: %zu bytes\n", total_output_size);
	printf("pass\n");

	fclose(in_fp);
	fclose(out_fp);

	return 0;
}

// ============== Uboot mode: SPL not encrypted, remaining part dynamic 16-byte alignment + 4-byte size header + 16-byte IV ==============
int aes_ecb_encrypt_uboot(const unsigned char *key, size_t key_len,
		const char *input_file,
		const char *output_file,
		size_t spl_size)
{
	FILE *in_fp, *out_fp;
	unsigned char in_buf[BUFFER_SIZE];
	unsigned char out_buf[BUFFER_SIZE];
	unsigned char size_header[4];  // 4-byte header, stores 16-byte aligned size
	AES_KEY aes_key;
	size_t total_read = 0;
	size_t spl_bytes = spl_size;
	long file_size;
	size_t encrypted_data_size;  // 16-byte aligned encrypted data size

	in_fp = fopen(input_file, "rb");
	if (!in_fp) {
		printf("Error: Cannot open file\n");
		return -1;
	}

	fseek(in_fp, 0, SEEK_END);
	file_size = ftell(in_fp);
	fseek(in_fp, 0, SEEK_SET);

	// Check if file is large enough
	if (file_size < spl_bytes) {
		printf("Error: File size is smaller than SPL size\n");
		fclose(in_fp);
		return -1;
	}

	// Set AES key
	if (set_aes_key(key, key_len, &aes_key) < 0) {
		fclose(in_fp);
		return -1;
	}

	// Calculate data size to encrypt (remaining part after removing SPL)
	size_t data_after_spl = file_size - spl_bytes;

	// Calculate dynamically padded size (16-byte aligned)
	size_t remainder = data_after_spl % AES_BLOCK_SIZE;
	if (remainder == 0) {
		encrypted_data_size = data_after_spl;  // Already 16-byte aligned
	} else {
		encrypted_data_size = data_after_spl + (AES_BLOCK_SIZE - remainder);
	}

	// Calculate total output size
	size_t total_output_size = spl_bytes + 4 + 16 + encrypted_data_size;  // SPL + size header + IV + encrypted data

	out_fp = fopen(output_file, "wb");
	if (!out_fp) {
		printf("Error: Cannot create output file\n");
		fclose(in_fp);
		return -1;
	}

	// 1. Process SPL part (not encrypted, output directly)
	if (spl_bytes > 0) {
		size_t spl_processed = 0;
		while (spl_processed < spl_bytes) {
			size_t bytes_to_read = BUFFER_SIZE;
			if (spl_processed + bytes_to_read > spl_bytes) {
				bytes_to_read = spl_bytes - spl_processed;
			}

			size_t bytes_read = fread(in_buf, 1, bytes_to_read, in_fp);
			if (bytes_read < bytes_to_read) {
				memset(in_buf + bytes_read, FILL_BYTE, bytes_to_read - bytes_read);
			}

			fwrite(in_buf, 1, bytes_to_read, out_fp);
			spl_processed += bytes_to_read;
			total_read += bytes_to_read;
		}
	}

	// 2. Write 4-byte size header (16-byte aligned encrypted data size)
	size_header[0] = (encrypted_data_size >> 24) & 0xFF;
	size_header[1] = (encrypted_data_size >> 16) & 0xFF;
	size_header[2] = (encrypted_data_size >> 8) & 0xFF;
	size_header[3] = encrypted_data_size & 0xFF;

	fwrite(size_header, 1, 4, out_fp);

	// 3. Write 16-byte IV (for ECB mode, IV is all zeros)
	unsigned char iv_zero[16] = {0};
	fwrite(iv_zero, 1, 16, out_fp);

	// 4. Encrypt remaining part (dynamic 16-byte alignment padding)
	size_t encrypted_processed = 0;

	while (encrypted_processed < encrypted_data_size) {
		size_t bytes_to_read = BUFFER_SIZE;
		if (encrypted_processed + bytes_to_read > encrypted_data_size) {
			bytes_to_read = encrypted_data_size - encrypted_processed;
		}

		// Check if this is the last block
		int is_last_block = (encrypted_processed + bytes_to_read >= encrypted_data_size);

		// Read remaining data from file
		size_t bytes_from_file = 0;
		if (total_read < file_size) {
			size_t remaining_in_file = file_size - total_read;
			size_t read_now = (bytes_to_read < remaining_in_file) ? 
				bytes_to_read : remaining_in_file;
			bytes_from_file = fread(in_buf, 1, read_now, in_fp);

			// If file data is insufficient and this is the last block, pad with 0xFF to 16-byte alignment
			if (bytes_from_file < bytes_to_read && is_last_block) {
				memset(in_buf + bytes_from_file, FILL_BYTE, bytes_to_read - bytes_from_file);
			} else if (bytes_from_file < bytes_to_read) {
				// If not the last block but insufficient read, might be end of file
				memset(in_buf + bytes_from_file, FILL_BYTE, bytes_to_read - bytes_from_file);
			}
		} else {
			// File already read completely, pad with 0xFF
			memset(in_buf, FILL_BYTE, bytes_to_read);
		}

		size_t blocks = bytes_to_read / AES_BLOCK_SIZE;
		for (size_t i = 0; i < blocks; i++) {
			AES_encrypt(in_buf + i * AES_BLOCK_SIZE, 
					out_buf + i * AES_BLOCK_SIZE, 
					&aes_key);
		}

		swap_buffer_to_big_endian(out_buf, bytes_to_read);

		fwrite(out_buf, 1, bytes_to_read, out_fp);
		encrypted_processed += bytes_to_read;
		total_read += bytes_to_read;
	}

	printf("Input size: %ld bytes\n", file_size);
	printf("Output size: %zu bytes\n", total_output_size);
	printf("pass\n");

	fclose(in_fp);
	fclose(out_fp);

	return 0;
}

// CBC mode uboot
int aes_cbc_encrypt_uboot(const unsigned char *key, size_t key_len,
		const unsigned char *iv,
		const char *input_file,
		const char *output_file,
		size_t spl_size)
{
	FILE *in_fp, *out_fp;
	unsigned char in_buf[BUFFER_SIZE];
	unsigned char out_buf[BUFFER_SIZE];
	unsigned char size_header[4];  // 4-byte header, stores 16-byte aligned size
	AES_KEY aes_key;
	unsigned char iv_copy[AES_BLOCK_SIZE];
	size_t total_read = 0;
	size_t spl_bytes = spl_size;
	long file_size;
	size_t encrypted_data_size;  // 16-byte aligned encrypted data size

	in_fp = fopen(input_file, "rb");
	if (!in_fp) {
		printf("Error: Cannot open file\n");
		return -1;
	}

	fseek(in_fp, 0, SEEK_END);
	file_size = ftell(in_fp);
	fseek(in_fp, 0, SEEK_SET);

	// Check if file is large enough
	if (file_size < spl_bytes) {
		printf("Error: File size is smaller than SPL size\n");
		fclose(in_fp);
		return -1;
	}

	// Set AES key
	if (set_aes_key(key, key_len, &aes_key) < 0) {
		fclose(in_fp);
		return -1;
	}

	// Calculate data size to encrypt (remaining part after removing SPL)
	size_t data_after_spl = file_size - spl_bytes;

	// Calculate dynamically padded size (16-byte aligned)
	size_t remainder = data_after_spl % AES_BLOCK_SIZE;
	if (remainder == 0) {
		encrypted_data_size = data_after_spl;  // Already 16-byte aligned
	} else {
		encrypted_data_size = data_after_spl + (AES_BLOCK_SIZE - remainder);
	}

	// Calculate total output size
	size_t total_output_size = spl_bytes + 4 + 16 + encrypted_data_size;  // SPL + size header + IV + encrypted data

	out_fp = fopen(output_file, "wb");
	if (!out_fp) {
		printf("Error: Cannot create output file\n");
		fclose(in_fp);
		return -1;
	}

	memcpy(iv_copy, iv, AES_BLOCK_SIZE);

	// 1. Process SPL part (not encrypted, output directly)
	if (spl_bytes > 0) {
		size_t spl_processed = 0;
		while (spl_processed < spl_bytes) {
			size_t bytes_to_read = BUFFER_SIZE;
			if (spl_processed + bytes_to_read > spl_bytes) {
				bytes_to_read = spl_bytes - spl_processed;
			}

			size_t bytes_read = fread(in_buf, 1, bytes_to_read, in_fp);
			if (bytes_read < bytes_to_read) {
				memset(in_buf + bytes_read, FILL_BYTE, bytes_to_read - bytes_read);
			}

			fwrite(in_buf, 1, bytes_to_read, out_fp);
			spl_processed += bytes_to_read;
			total_read += bytes_to_read;
		}
	}

	// 2. Write 4-byte size header (16-byte aligned encrypted data size)
	size_header[0] = (encrypted_data_size >> 24) & 0xFF;
	size_header[1] = (encrypted_data_size >> 16) & 0xFF;
	size_header[2] = (encrypted_data_size >> 8) & 0xFF;
	size_header[3] = encrypted_data_size & 0xFF;

	fwrite(size_header, 1, 4, out_fp);

	// 3. Write 16-byte IV
	fwrite(iv, 1, 16, out_fp);

	// 4. CBC encrypt remaining part (dynamic 16-byte alignment padding)
	size_t encrypted_processed = 0;

	while (encrypted_processed < encrypted_data_size) {
		size_t bytes_to_read = BUFFER_SIZE;
		if (encrypted_processed + bytes_to_read > encrypted_data_size) {
			bytes_to_read = encrypted_data_size - encrypted_processed;
		}

		// Check if this is the last block
		int is_last_block = (encrypted_processed + bytes_to_read >= encrypted_data_size);

		// Read remaining data from file
		size_t bytes_from_file = 0;
		if (total_read < file_size) {
			size_t remaining_in_file = file_size - total_read;
			size_t read_now = (bytes_to_read < remaining_in_file) ? 
				bytes_to_read : remaining_in_file;
			bytes_from_file = fread(in_buf, 1, read_now, in_fp);

			// If file data is insufficient and this is the last block, pad with 0xFF to 16-byte alignment
			if (bytes_from_file < bytes_to_read && is_last_block) {
				memset(in_buf + bytes_from_file, FILL_BYTE, bytes_to_read - bytes_from_file);
			} else if (bytes_from_file < bytes_to_read) {
				// If not the last block but insufficient read, might be end of file
				memset(in_buf + bytes_from_file, FILL_BYTE, bytes_to_read - bytes_from_file);
			}
		} else {
			// File already read completely, pad with 0xFF
			memset(in_buf, FILL_BYTE, bytes_to_read);
		}

		AES_cbc_encrypt(in_buf, out_buf, bytes_to_read, &aes_key, iv_copy, AES_ENCRYPT);
		swap_buffer_to_big_endian(out_buf, bytes_to_read);

		fwrite(out_buf, 1, bytes_to_read, out_fp);
		encrypted_processed += bytes_to_read;
		total_read += bytes_to_read;
	}

	printf("Input size: %ld bytes\n", file_size);
	printf("Output size: %zu bytes\n", total_output_size);
	printf("pass\n");

	fclose(in_fp);
	fclose(out_fp);

	return 0;
}

int main(int argc, char *argv[])
{
	// Parameter check
	if (argc < 2) {
		print_help(argv[0]);
		return 1;
	}

	// Check mode
	if (strcmp(argv[1], "0") != 0 && strcmp(argv[1], "1") != 0) {
		printf("Error: First parameter must be 0 (full encryption mode) or 1 (uboot mode)\n");
		print_help(argv[0]);
		return 1;
	}

	int is_uboot_mode = (strcmp(argv[1], "1") == 0);

	// Check encryption mode
	if (argc < 3 || (strcmp(argv[2], "ecb") != 0 && strcmp(argv[2], "cbc") != 0)) {
		printf("Error: Second parameter must be 'ecb' or 'cbc'\n");
		print_help(argv[0]);
		return 1;
	}

	int mode_cbc = (strcmp(argv[2], "cbc") == 0);

	// Check parameter count
	if (is_uboot_mode) {
		// Uboot mode: only need SPL size
		if ((mode_cbc && argc != 8) || (!mode_cbc && argc != 7)) {
			printf("Error: Incorrect number of parameters for uboot mode\n");
			print_help(argv[0]);
			return 1;
		}
	} else {
		// Full encryption mode
		if ((mode_cbc && argc != 7) || (!mode_cbc && argc != 6)) {
			printf("Error: Incorrect number of parameters for full encryption mode\n");
			print_help(argv[0]);
			return 1;
		}
	}

	// Parse parameters
	const char *key_hex;
	const char *iv_hex = NULL;
	const char *input_file;
	const char *output_file;
	const char *spl_kb_str = NULL;

	if (is_uboot_mode) {
		// Uboot mode parameter parsing
		if (mode_cbc) {
			// Mode: 1 cbc <key> <IV> <input_file> <output_file> <SPL_size_KB>
			key_hex = argv[3];
			iv_hex = argv[4];
			input_file = argv[5];
			output_file = argv[6];
			spl_kb_str = argv[7];
		} else {
			// Mode: 1 ecb <key> <input_file> <output_file> <SPL_size_KB>
			key_hex = argv[3];
			input_file = argv[4];
			output_file = argv[5];
			spl_kb_str = argv[6];
		}
	} else {
		// Full encryption mode parameter parsing
		if (mode_cbc) {
			// Mode: 0 cbc <key> <IV> <input_file> <output_file>
			key_hex = argv[3];
			iv_hex = argv[4];
			input_file = argv[5];
			output_file = argv[6];
		} else {
			// Mode: 0 ecb <key> <input_file> <output_file>
			key_hex = argv[3];
			input_file = argv[4];
			output_file = argv[5];
		}
	}

	// Convert key (maximum support 32 bytes = 256 bits)
	unsigned char key[32];
	size_t key_len = hex_to_bytes(key_hex, key, sizeof(key));
	if (key_len <= 0) {
		return 1;
	}

	// CBC mode needs IV, ECB mode uses all-zero IV
	unsigned char iv[16] = {0};
	if (mode_cbc) {
		if (hex_to_bytes(iv_hex, iv, sizeof(iv)) != 16) {  // IV must be 16 bytes
			printf("Error: IV must be 32 hexadecimal characters (16 bytes)\n");
			return 1;
		}
	}

	// Execute encryption
	if (is_uboot_mode) {
		// Uboot mode: only need SPL size, don't need total size
		size_t spl_size = 0;
		if (spl_kb_str) {
			long spl_kb = atol(spl_kb_str);
			if (spl_kb <= 0) {
				printf("Error: SPL size must be a positive integer (unit: KB)\n");
				return 1;
			}
			spl_size = spl_kb * 1024;
		}

		if (mode_cbc) {
			return aes_cbc_encrypt_uboot(key, key_len, iv, input_file, output_file, spl_size);
		} else {
			return aes_ecb_encrypt_uboot(key, key_len, input_file, output_file, spl_size);
		}
	} else {
		// Full encryption mode: direct call
		if (mode_cbc) {
			return aes_cbc_encrypt_uimage(key, key_len, iv, input_file, output_file);
		} else {
			return aes_ecb_encrypt_uimage(key, key_len, input_file, output_file);
		}
	}
}
