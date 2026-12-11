/*
 * Reboot counter command
 *
 * Licensed under the GPL-2 or later.
 */

#include <common.h>
#include <command.h>
#include <malloc.h>

#define REBOOTNUM_ENV_NAME "rebootnum"

static int rebootnum_parse(const char *value, ulong *number)
{
	ulong digit;
	ulong parsed = 0;

	if (value == NULL || *value == '\0')
		return -1;

	while (*value) {
		if (*value < '0' || *value > '9')
			return -1;

		digit = *value - '0';
		if (parsed > ((~0UL - digit) / 10))
			return -1;

		parsed = parsed * 10 + digit;
		value++;
	}

	*number = parsed;
	return 0;
}

static int do_rebootnum(cmd_tbl_t *cmdtp, int flag, int argc,
			char * const argv[])
{
	const char *old_value;
	char *old_value_copy = NULL;
	ulong current;
	ulong next;
	int reset;

	if (argc == 1) {
		reset = 0;
	} else if (argc == 2 && !strcmp(argv[1], "0")) {
		reset = 1;
	} else {
		return CMD_RET_USAGE;
	}

	old_value = getenv(REBOOTNUM_ENV_NAME);
	if (reset) {
		current = 0;
	} else if (old_value == NULL) {
		current = 0;
	} else if (rebootnum_parse(old_value, &current)) {
		printf("Error: invalid rebootnum value '%s'\n", old_value);
		return CMD_RET_FAILURE;
	}

	printf("rebootnum=%lu\n", current);
	if (!reset && current == ~0UL) {
		printf("Error: rebootnum overflow\n");
		return CMD_RET_FAILURE;
	}

	next = reset ? 0 : current + 1;
	if (old_value != NULL) {
		old_value_copy = malloc(strlen(old_value) + 1);
		if (old_value_copy == NULL) {
			printf("Error: unable to save rebootnum\n");
			return CMD_RET_FAILURE;
		}
		strcpy(old_value_copy, old_value);
	}

	if (setenv_ulong(REBOOTNUM_ENV_NAME, next)) {
		printf("Error: unable to set rebootnum\n");
		free(old_value_copy);
		return CMD_RET_FAILURE;
	}

	if (saveenv()) {
		printf("Error: failed to save rebootnum\n");
		if (old_value != NULL)
			setenv(REBOOTNUM_ENV_NAME, old_value_copy);
		else
			setenv(REBOOTNUM_ENV_NAME, NULL);
		free(old_value_copy);
		return CMD_RET_FAILURE;
	}

	free(old_value_copy);
	return CMD_RET_SUCCESS;
}

U_BOOT_CMD(
	rn, 2, 0, do_rebootnum,
	"print and increment the reboot counter",
	"rn\n"
	"    - print rebootnum and increment it in the saved environment\n"
	"rn 0\n"
	"    - reset rebootnum to zero in the saved environment"
);
