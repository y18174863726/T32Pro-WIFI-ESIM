#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <dirent.h>
#include <pthread.h>
#include <sys/types.h>
#include <fcntl.h>
#include <syslog.h>
#include <stdint.h>
#include <stdbool.h>
#include <errno.h>
#include <termios.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <signal.h>
#include <getopt.h>
#include <limits.h>
#include <semaphore.h>

#include "env_management.h"

#define TAG_FILE_PATH "/dev/mtdblock1"
#define TAG_TMP_PATH "/tmp/.tag_env_info"

#define MAX_TAG_SIZE (64 * 1024)
#define HALF_TAG_SIZE (MAX_TAG_SIZE / 2)
#define SEGMENT_SIZE (4 * 1024)
#define MAX_CMDLINE_LENGTH 1024
#define MAX_HEAD_SIZE 4 /* head size for each segment */
#define TAG_HEAD						0xa108c309
#define TAG_END							0x55aacc33

/*default:0KB ~ 3KB*/
#define TAG_INFO_OFFSET					0
#define TAG_INFO_SIZE					SEGMENT_SIZE /* 4K bytes */
/*default:3KB ~ 4KB*/
#define SFC_INIT_OFFSET					(3 * 1024)
#define SFC_INIT_SIZE					(1 * 1024)
/*default:4KB ~ 8KB*/
#define SENSOR_INIT_OFFSET				(TAG_INFO_OFFSET + TAG_INFO_SIZE)
#define SENSOR_INIT_MAX_SIZE			SEGMENT_SIZE /* 4K bytes */
/*default:8KB ~ 12KB*/
#define CMDLINE_OFFSET					(SENSOR_INIT_OFFSET + SENSOR_INIT_MAX_SIZE)
#define CMDLINE_MAX_SIZE				SEGMENT_SIZE /* 4K bytes */
/*default:12KB ~ 16KB*/
#define BOOTINFO_OFFSET					(CMDLINE_OFFSET + CMDLINE_MAX_SIZE)
#define BOOTINFO_MAX_SIZE				SEGMENT_SIZE /* 4K bytes */
/*default:16KB ~ 20KB*/
#define AE_TABLE_OFFSET					(BOOTINFO_OFFSET + BOOTINFO_MAX_SIZE)
#define AE_TABLE_MAX_SIZE				SEGMENT_SIZE /* 4K bytes */
/*default:20KB ~ 24KB*/
#define USER0_OFFSET					(AE_TABLE_OFFSET + AE_TABLE_MAX_SIZE)
#define USER0_MAX_SIZE					SEGMENT_SIZE /* 4K bytes */
/*default:24KB ~ 28KB*/
#define FWINFO_OFFSET					(USER0_OFFSET + USER0_MAX_SIZE)
#define FWINFO_MAX_SIZE					SEGMENT_SIZE /* the last 4K bytes */
/*default:28KB ~ 32KB*/
#define ENV_OFFSET						(FWINFO_OFFSET + FWINFO_MAX_SIZE)
#define ENV_MAX_SIZE					SEGMENT_SIZE /* 4K bytes */

#define TAG_SIZE						MAX_TAG_SIZE

static pthread_mutex_t mutex;
static const char g_fw_env_head[4] = {'E', 'N', 'V', 'I'};


#define TAG_ENV_SEM_NAME "tag_env_lock"
static sem_t *g_semid = SEM_FAILED;

static inline sigset_t tag_env_lock(void)
{
	sigset_t newmask, oldmask;
	sigemptyset(&newmask);
	sigaddset(&newmask, SIGINT);
	sigaddset(&newmask, SIGKILL);
	sigaddset(&newmask, SIGTERM);
	sigprocmask(SIG_BLOCK, &newmask, &oldmask);

	if (g_semid)
		sem_wait(g_semid);

	return oldmask;
}

static inline void tag_env_unlock(sigset_t mask_restore)
{
	if (g_semid)
		sem_post(g_semid);

	sigprocmask(SIG_SETMASK, &mask_restore, NULL);
}

static int tag_env_lock_init()
{
	const char* semName = TAG_ENV_SEM_NAME;

	if(g_semid)
		return 0;

	g_semid = sem_open(semName, O_CREAT, 0644, 1);
	if (g_semid == SEM_FAILED) {
		printf("unable to create semaphore: %s\n", strerror(errno));
		return -1;
    }

	return 0;
}

static int tag_env_lock_exit()
{
	if (g_semid != SEM_FAILED) {
		sem_close(g_semid);
		g_semid = SEM_FAILED;
	}

	return 0;
}

static int get_fw_env(const char *tag_path, char *fw_env, int max_size)
{
	uint8_t *wr_buf = (uint8_t *)malloc(SEGMENT_SIZE);
	if (wr_buf == NULL) {
		printf("malloc tag buffer failed:%s\n", strerror(errno));
		return -1;
	}
	memset(wr_buf, 0xff, SEGMENT_SIZE);

	int tag_fd = open(tag_path, O_RDWR);
	if (tag_fd < 0) {
		printf("%s can't be read: %s\n", tag_path, strerror(errno));
		free(wr_buf);
		return -1;
	}

	lseek(tag_fd, ENV_OFFSET, SEEK_SET);

	int tag_len = read(tag_fd, wr_buf, SEGMENT_SIZE);
	if (tag_len < 0) {
		printf("read tag file failed:%s\n", strerror(errno));
		free(wr_buf);
		close(tag_fd);
		return -1;
	} else if (tag_len == 0) {
		printf("empty tag file\n");
		free(wr_buf);
		close(tag_fd);
		return -1;
	} else if (tag_len != SEGMENT_SIZE) {
		printf("invalid tag size:%d\n", tag_len);
		free(wr_buf);
		close(tag_fd);
		return -1;
	}

	uint32_t *fw_env_head_p = (uint32_t *)&g_fw_env_head;

	if (*(uint32_t *)wr_buf != *fw_env_head_p) {
		printf("Invalid fw env\n");
		free(wr_buf);
		close(tag_fd);
		return -1;
	}

	int i = 0;
	int max = (SEGMENT_SIZE - MAX_HEAD_SIZE) < (max_size - 1) ? (SEGMENT_SIZE - MAX_HEAD_SIZE) : (max_size - 1);

	for(i = 0; i < max; i++) {
		if(wr_buf[i] == 0xff) {
			wr_buf[i] = 0x0;
		}
	}

	strncpy(fw_env, (char *)wr_buf + MAX_HEAD_SIZE, strlen(wr_buf + MAX_HEAD_SIZE) < max_size ? strlen(wr_buf + MAX_HEAD_SIZE) : max_size - 1);
	free(wr_buf);
	close(tag_fd);

	return 0;
}

static int set_fw_env(const char *tag_path, char *fw_env, int size)
{
	int ret = 0;
	int write_size = 0;
	uint8_t *wr_buf = (uint8_t *)malloc(SEGMENT_SIZE);
	if (wr_buf == NULL) {
		printf("malloc tag buffer failed:%s\n", strerror(errno));
		return -1;
	}
	memset(wr_buf, 0xff, SEGMENT_SIZE);

	int tag_fd = open(tag_path, O_RDWR);
	if (tag_fd < 0) {
		printf("%s can't be read: %s\n", tag_path, strerror(errno));
		free(wr_buf);
		return -1;
	}

	lseek(tag_fd, ENV_OFFSET, SEEK_SET);

	*(uint32_t *)wr_buf = *(uint32_t *)&g_fw_env_head;
	write_size = (ENV_MAX_SIZE - MAX_HEAD_SIZE) < size ? (ENV_MAX_SIZE - MAX_HEAD_SIZE) : size;
	strncpy((void *)(wr_buf + MAX_HEAD_SIZE), fw_env, write_size);
	write_size += MAX_HEAD_SIZE;

	ret = write(tag_fd, wr_buf, write_size);
	if (ret != write_size) {
		printf("write tag failed\n");
		free(wr_buf);
		close(tag_fd);
		return -1;
	}

	free(wr_buf);
	close(tag_fd);
	return 0;
}

int cmdline_init_env(void)
{
	int ret = 0;
	char fw_env[2048] = "";
	FILE *fb = NULL;

	ret = tag_env_lock_init();
	if(ret < 0) {
		printf("tag env lock init failed\n");
		return -1;
	}

	sigset_t mask;
	mask = tag_env_lock();

	ret = get_fw_env(TAG_FILE_PATH, fw_env, 2048);
	if (ret < 0) {
		printf("Invalid fw env\n");
		tag_env_unlock(mask);
		tag_env_lock_exit();
		return -1;
	}

	fb = fopen(TAG_TMP_PATH, "w+");
	if(fb == NULL) {
		printf("open /tmp/cmdline failed\n");
		tag_env_unlock(mask);
		tag_env_lock_exit();
		return -1;
	}

	fwrite(fw_env, 1, strlen(fw_env), fb);
	fclose(fb);

	tag_env_unlock(mask);
	return 0;
}

int cmdline_exit_env(void)
{
	tag_env_lock_exit();
	return 0;
}

int cmdline_update_env(void)
{

	int ret = 0;
	char fw_env_tag[2048] = "";
	char fw_env_tmp[2048] = "";
	FILE *fb = NULL;

	sigset_t mask;
	mask = tag_env_lock();

	ret = get_fw_env(TAG_FILE_PATH, fw_env_tag, 2048);
	if (ret < 0) {
		printf("Invalid fw env\n");
		tag_env_unlock(mask);
		return -1;
	}

	fb = fopen(TAG_TMP_PATH, "r");
	if(fb == NULL) {
		printf("open %s failed\n", TAG_TMP_PATH);
		tag_env_unlock(mask);
		return -1;
	}

	ret = fread(fw_env_tmp, 1, sizeof(fw_env_tmp), fb);
	if(ret < 0) {
		printf("read fw env info failed\n");
		fclose(fb);
		tag_env_unlock(mask);
		return -1;
	}

	/*printf("Old: %s New:%s\n", fw_env_tag, fw_env_tmp);*/

	if(strcmp(fw_env_tag, fw_env_tmp) != 0) {
		printf("Env Will Update\n");
		ret = set_fw_env(TAG_FILE_PATH, fw_env_tmp, (strlen(fw_env_tmp) + 1));
		if(ret < 0) {
			printf("set fw env info failed\n");
			fclose(fb);
			tag_env_unlock(mask);
			return -1;
		}
	}

	fclose(fb);
	tag_env_unlock(mask);
	return 0;
}

static void env_lock()
{
	static int lock_init = 0;
	if(lock_init == 0) {
		pthread_mutex_init(&mutex, NULL);
		lock_init = 1;
	}
	pthread_mutex_lock(&mutex);
}

static void env_unlock()
{
	pthread_mutex_unlock(&mutex);
}

/**
 * file data type:
 *	[token1]
 *	parameter1=value1
 *	parameter2=value2
 *	[token2]
 *	parameter1=value1
 *	parameter2=value2
 *
 * input:
 *	@filename:env name
 *	@token:env token
 *	@parameter:parameter in token
 *	@value:return value, parameter value
 *
 * output:
 *	value length(char *)
 */
int read_env(const char *src, const char *token, const char *parameter, char *value)
{
	int ret = 0;

	char token_buffer[100] = "";
	char *file_buffer = NULL;
	char *temp_buffer = NULL;
	char *temp_start_p = NULL;
	char *temp_end_p = NULL;
	char *parameter_p = NULL;

	env_lock();

	file_buffer = (char *)src;
	if( file_buffer == NULL ) {
		printf("ERROR: file buffer malloc failed\n");
		ret = -1;
		goto read_out;
	}

	/* find the token in file_buffer and copy to temp_buffer*/
	sprintf(token_buffer, "%s]", token);
	temp_start_p = strstr(file_buffer, token);
	if( temp_start_p == NULL ) {
		printf("ERROR: serch the %s token failed\n", token);
		ret = -1;
		goto file_read_out;
	}

	temp_end_p = strchr(temp_start_p, '[');
	if( temp_end_p == NULL ) {
		temp_buffer = (char *)malloc(strlen(temp_start_p)+1);
		if( temp_buffer == NULL ) {
			printf("ERROR: temp_buffer malloc failed %s, %d\n", __func__, __LINE__);
			ret = -1;
			goto file_read_out;
		}
		memset(temp_buffer, 0x00, strlen(temp_start_p)+1);
		strcpy(temp_buffer, temp_start_p);
	} else {
		temp_buffer = (char *)malloc(temp_end_p-temp_start_p+1);
		if( temp_buffer == NULL ) {
			printf("ERROR: temp_buffer malloc failed %s, %d\n", __func__, __LINE__);
			ret = -1;
			goto file_read_out;
		}
		memset(temp_buffer, 0x00, temp_end_p-temp_start_p+1);
		strncpy(temp_buffer, temp_start_p, temp_end_p-temp_start_p);
	}

	/* find the parameter in temp_buffer */
	while(1) {
		/* if find but don't parameter we need, continue search */
		if (parameter_p != NULL)
			parameter_p = strstr(parameter_p+strlen(parameter), parameter);
		else /* first serch */
			parameter_p = strstr(temp_buffer, parameter);

		/* not find */
		if( parameter_p == NULL ) {
			//printf("ERROR: no %s this parameter in %s file\n", parameter, filename);
			ret = -1;
			goto temp_read_out;
		}

		/* find but don't we need */
		if( *(parameter_p + strlen(parameter)) != '=' )
			continue;
		else /* already find */
			break;
	}

	/* get the parameter value */
	parameter_p = strchr(parameter_p, '=');
	if( parameter_p == NULL ) {
		printf("ERROR: %s parameter no value\n", parameter);
		ret = -1;
		goto temp_read_out;
	}
	strtok(parameter_p, ";");

	/* copy the parameter value to return (char *value) */
	strcpy(value, parameter_p+1);
	//printf("%s = %s\n", parameter, value);
	ret = strlen(value);
temp_read_out:
	free(temp_buffer);
file_read_out:
read_out:

	env_unlock();
	return ret;
}

/**
 *           temp_start_p                       temp_end_p
 *                |                                  |
 *  -------------------------------------------------------------- file_buffer
 *                |   parameter_p    parameter_end_p |
 *                |       |                  |       |
 *                ------------------------------------             temp_buffer
 *                        |------------------|					   parameter_buffer
 */
int write_env(char *dst, int dst_size, char *token, char *parameter, char *value)
{
	int ret = 0;

	char token_buffer[100] = "";
	char file_buffer[1024] = "";
	char *temp_buffer = NULL;
	char *temp_start_p = NULL;
	char *temp_end_p = NULL;
	char *parameter_p = NULL;
	char *parameter_end_p = NULL;
	char *parameter_buffer = (char *)malloc(256);

	env_lock();
	/* check parameter_buffer malloc is successful and memset */
	if( parameter_buffer == NULL ) {
		printf("malloc parameter_buffer error \n");
		ret = -1;
		goto write_out;
	}
	memset(parameter_buffer, 0x00, 256);

	strcpy(file_buffer, dst);

	/* find the token in file_buffer, if don't find, create it */
	sprintf(token_buffer, "%s]", token);
	if( strlen(file_buffer) < strlen(token_buffer) )
		temp_start_p = NULL;
	else
		temp_start_p = strstr(file_buffer, token_buffer);
	if( temp_start_p == NULL ) {
		if(value) {
			sprintf(parameter_buffer, "[%s];%s=%s;", token, parameter, value);
			strcat(dst, parameter_buffer);
		}
		goto file_write_out;
	}

	/* if token already created, copy token data to temp buffer */
	temp_end_p = strchr(temp_start_p, '[');
	if( temp_end_p == NULL ) {
		temp_end_p = file_buffer + strlen(file_buffer);
		temp_buffer = (char *)malloc(strlen(temp_start_p)+1);
		if( temp_buffer == NULL ) {
			printf("ERROR: temp_buffer malloc failed %s, %d\n", __func__, __LINE__);
			ret = -1;
			goto file_write_out;
		}
		memset(temp_buffer, 0x00, strlen(temp_start_p)+1);
		strcpy(temp_buffer, temp_start_p);
	} else {
		temp_buffer = (char *)malloc(temp_end_p-temp_start_p+1);
		if( temp_buffer == NULL ) {
			printf("ERROR: temp_buffer malloc failed %s, %d\n", __func__, __LINE__);
			ret = -1;
			goto file_write_out;
		}
		memset(temp_buffer, 0x00, temp_end_p-temp_start_p+1);
		strncpy(temp_buffer, temp_start_p, temp_end_p-temp_start_p);
	}

	/* find the parameter in temp_buffer */
	while(1) {
		/* if find but don't parameter we need, continue search */
		if (parameter_p != NULL)
			parameter_p = strstr(parameter_p+strlen(parameter), parameter);
		else /* first serch */
			parameter_p = strstr(temp_buffer, parameter);
		/* already find */
		if( (parameter_p != NULL) && (*(parameter_p+strlen(parameter)) == '=')) {
			parameter_end_p = strstr(parameter_p, ";");
			if( parameter_end_p == NULL ) {
				printf("parameter_end_p is NULL\n");
			}
			memset(dst, 0x0, dst_size);
			strncpy(dst, file_buffer, (temp_start_p+(parameter_p-temp_buffer)-file_buffer));
			if(value) {
				sprintf(parameter_buffer, "%s=%s", parameter, value);
				strcat(dst, parameter_buffer);
				strcat(dst, (char *)(temp_start_p+(parameter_end_p-temp_buffer)));
			} else {
				strcat(dst, (char *)(temp_start_p+((parameter_end_p+1)-temp_buffer)));
			}
			break;
		} else if(parameter_p != NULL){ /* find but not we need */
			continue;
		}else { /* not find */
			memset(dst, 0x0, dst_size);
			strncpy(dst, file_buffer, temp_end_p-file_buffer);
			if(value) {
				sprintf(parameter_buffer, "%s=%s;", parameter, value);
				strcat(dst, parameter_buffer);
			}
			strcat(dst, temp_end_p);
			break;
		}
	}

	free(temp_buffer);
file_write_out:
	free(parameter_buffer);
write_out:

	env_unlock();
	return ret;
}

#define CMD_LINE TAG_TMP_PATH
int cmdline_get_env(char *token, char *param, char *result)
{
	char buf[1024] = "";
	int ret;
	char *p = NULL;

	sigset_t mask;
	mask = tag_env_lock();

	FILE *fb = fopen(CMD_LINE, "r");
	if(fb == NULL) {
		printf( "%s open file (%s) error\n", __func__, CMD_LINE);
		tag_env_unlock(mask);
		return -1;
	}

	ret = fread(buf, 1, sizeof(buf), fb);
	if(ret <= 0) {
		printf( "%s fread (%s) error\n", __func__, CMD_LINE);
		tag_env_unlock(mask);
		return -1;
	}

	fclose(fb);

	p = strstr(buf, "senv;");
	if(p == NULL) {
		printf( "%s fread (%s) error\n", __func__, CMD_LINE);
		tag_env_unlock(mask);
		return -1;
	}

	ret = read_env(p+5, token, param, result);
	tag_env_unlock(mask);

	return ret;
}

int cmdline_set_env(char *token, char *param, char *value)
{
	char cmdline[1024] = "";
	char buf[1024] = "";
	char env[1024] = "";
	char *ps = NULL, *pe = NULL;
	int ret = 0;

	sigset_t mask;
	mask = tag_env_lock();

	FILE *fb = fopen(CMD_LINE, "r");
	if(fb == NULL) {
		printf( "%s open file (%s) error\n", __func__, CMD_LINE);
		tag_env_unlock(mask);
		return -1;
	}

	ret = fread(cmdline, 1, sizeof(cmdline), fb);
	if(ret <= 0) {
		printf( "%s fread (%s) error\n", __func__, CMD_LINE);
		tag_env_unlock(mask);
		return -1;
	}

	fclose(fb);

	//printf("%s: cmdLine: %s\n", __func__, cmdline);

	ps = strstr(cmdline, "senv;");
	if(ps == NULL) {
		printf( "%s fread (%s) error\n", __func__, CMD_LINE);
		tag_env_unlock(mask);
		return -1;
	}

	pe = strstr(cmdline, "eenv");
	if(pe == NULL) {
		printf( "%s fread (%s) error\n", __func__, CMD_LINE);
		tag_env_unlock(mask);
		return -1;
	}

	strncpy(buf, ps+5, (pe-(ps+5)));
	//printf("%s: buf: %s, token:%s, param:%s value:%s\n", __func__, buf, token, param, value);
	write_env(buf, sizeof(buf), token, param, value);

	//sprintf(env, "tag_generator --update --env=\"senv;%seenv;\" --tag_path=/dev/mtdblock1", buf);
	sprintf(env, "senv;%seenv;", buf);
	/*system(env);*/

	//printf("%s: %s\n", __func__, buf);

	fb = fopen(CMD_LINE, "w+");
	if(fb == NULL) {
		printf( "%s open file (%s) error\n", __func__, CMD_LINE);
		tag_env_unlock(mask);
		return -1;
	}

	ret = fwrite(env, 1, strlen(env), fb);
	if(ret <= 0) {
		printf( "%s fread (%s) error\n", __func__, CMD_LINE);
		tag_env_unlock(mask);
		return -1;
	}

	fclose(fb);

	tag_env_unlock(mask);
	return 0;
}
