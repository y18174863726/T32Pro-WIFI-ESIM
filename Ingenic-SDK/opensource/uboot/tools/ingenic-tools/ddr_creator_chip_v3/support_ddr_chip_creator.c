/*
 * support_ddr_chip_creator - support_ddr_chip.h 的主机侧生成器
 *
 * 递归扫描 DDR 颗粒参数头文件树(include/ddr/chips-v3)，从每个叶子头文件中
 * 提取导出的颗粒时序表宏，生成一个头文件，该头文件：
 *   - 以 CONFIG_<base> 为门控 #include 每个颗粒头
 *   - 为每款颗粒定义辅助宏 __SDC_<base>：当 CONFIG_<base> 被定义时展开为
 *     颗粒时序表条目，否则展开为空
 *   - 把所有辅助宏拼接成 CONFIG_SUPPORT_DDR_CHIP
 *
 * 所谓"导出的时序表宏"，是指形如
 *      #define <NAME> \
 * 且其下一非空行以 '{' 开头(结构体初始化体)的宏。
 * 每个叶子头文件导出一个颗粒配置宏。x8 单颗与双颗分别放在普通目录和
 * *_DUAL 目录中，因而可使用各自独立的频率及时序配置。
 *
 * 用法: support_ddr_chip_creator <scan-root> <include-prefix>
 *   scan-root      颗粒头文件树的绝对路径
 *   include-prefix 生成的 #include 指令所用的路径前缀，例如
 *                  "ddr/chips-v3" -> #include <ddr/chips-v3/.../foo.h>
 */

#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

/* 板级配置：提供 CONFIG_DDR_SELECT_LIST(GPIO 选型的颗粒清单)。 */
#include <config.h>

/* 借 enum 尾哨兵从 CONFIG_DDR_SELECT_LIST 求出颗粒数量。 */
#ifdef CONFIG_DDR_SELECT_LIST
#define X(ddr_num, name, freq) ddr_num,
enum { CONFIG_DDR_SELECT_LIST CONFIG_DDR_NUM };
#undef X
#endif

#define MAX_MACROS_PER_FILE 8
#define MAX_ENTRIES 512
#define PATH_MAX_LEN 1024
#define NAME_MAX_LEN 128

struct chip_entry {
	char base[NAME_MAX_LEN];              /* 基础宏 / 配置门控名 */
	char rel[PATH_MAX_LEN];               /* 相对扫描根的路径 */
	char stem[NAME_MAX_LEN];              /* 去掉扩展名的文件名 */
	char macros[MAX_MACROS_PER_FILE][NAME_MAX_LEN];
	int macro_count;
};

static struct chip_entry entries[MAX_ENTRIES];
static int entry_count;

static int is_header(const char *name)
{
	size_t len = strlen(name);
	return len > 2 && name[len - 2] == '.' && name[len - 1] == 'h';
}

/* 非颗粒叶子头文件，需跳过。 */
static int is_skipped(const char *name)
{
	return strcmp(name, "ddr_chip.h") == 0 ||
	       strcmp(name, "support_ddr_chip.h") == 0;
}

/* 匹配导出的时序表宏："#define <NAME> \" 后接一个以 "{" 开头的行。 */
static int parse_macro_name(const char *line, char *out, size_t out_sz)
{
	const char *p = line;
	const char *name;
	size_t n;

	while (*p == ' ' || *p == '\t')
		p++;
	if (strncmp(p, "#define", 7) != 0)
		return 0;
	p += 7;
	if (*p != ' ' && *p != '\t')
		return 0;
	while (*p == ' ' || *p == '\t')
		p++;

	name = p;
	while (isalnum((unsigned char)*p) || *p == '_')
		p++;
	n = (size_t)(p - name);
	if (n == 0 || n >= out_sz)
		return 0;

	/* 只接受以行续行符结尾的对象式宏。 */
	while (*p == ' ' || *p == '\t')
		p++;
	if (*p != '\\')
		return 0;

	/* 只保留 DDR 颗粒宏；排除 CONFIG_*、头文件保护宏、INIT 等。 */
	if (strncmp(name, "DDR", 3) != 0 && strncmp(name, "LPDDR", 5) != 0)
		return 0;

	memcpy(out, name, n);
	out[n] = '\0';
	return 1;
}

static int line_is_open_brace(const char *line)
{
	while (*line == ' ' || *line == '\t')
		line++;
	return *line == '{';
}

static void derive_stem(const char *fname, char *out, size_t out_sz)
{
	size_t len = strlen(fname);
	if (len >= 2 && fname[len - 2] == '.' && fname[len - 1] == 'h')
		len -= 2;
	if (len >= out_sz)
		len = out_sz - 1;
	memcpy(out, fname, len);
	out[len] = '\0';
}

static void add_macro(struct chip_entry *e, const char *name)
{
	int i;
	for (i = 0; i < e->macro_count; i++)
		if (strcmp(e->macros[i], name) == 0)
			return;
	if (e->macro_count < MAX_MACROS_PER_FILE)
		strcpy(e->macros[e->macro_count++], name);
}

/* 选出配置门控宏；兼容仍在同一文件导出 SINGLE/DUAL 的旧头文件。 */
static const char *pick_base(struct chip_entry *e)
{
	int i;
	size_t len;
	for (i = 0; i < e->macro_count; i++) {
		len = strlen(e->macros[i]);
		if (len < 5 || strcmp(e->macros[i] + len - 5, "_DUAL") != 0)
			return e->macros[i];
	}
	return e->macro_count ? e->macros[0] : NULL;
}

static void scan_file(const char *abspath, const char *relpath, const char *fname)
{
	FILE *fp;
	char line[2048];
	char pending[NAME_MAX_LEN];
	int have_pending = 0;
	struct chip_entry e;
	const char *base;

	fp = fopen(abspath, "r");
	if (!fp) {
		fprintf(stderr, "support_ddr_chip_creator: cannot open %s\n", abspath);
		return;
	}

	memset(&e, 0, sizeof(e));
	while (fgets(line, sizeof(line), fp)) {
		if (have_pending) {
			/* 一般不会出现空续行，但容错处理 */
			if (line[0] == '\n' || line[0] == '\r')
				continue;
			if (line_is_open_brace(line))
				add_macro(&e, pending);
			have_pending = 0;
		}
		if (parse_macro_name(line, pending, sizeof(pending)))
			have_pending = 1;
	}
	fclose(fp);

	if (e.macro_count == 0)
		return;

	base = pick_base(&e);
	if (!base)
		return;

	if (entry_count >= MAX_ENTRIES) {
		fprintf(stderr, "support_ddr_chip_creator: too many entries\n");
		return;
	}

	strcpy(e.base, base);
	strcpy(e.rel, relpath);
	derive_stem(fname, e.stem, sizeof(e.stem));
	entries[entry_count++] = e;
}

static void walk(const char *absdir, const char *reldir, const char *prefix)
{
	DIR *d = opendir(absdir);
	struct dirent *de;

	if (!d) {
		fprintf(stderr, "support_ddr_chip_creator: cannot open dir %s\n", absdir);
		return;
	}

	while ((de = readdir(d)) != NULL) {
		char abspath[PATH_MAX_LEN];
		char relpath[PATH_MAX_LEN];
		struct stat st;

		if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0)
			continue;

		snprintf(abspath, sizeof(abspath), "%s/%s", absdir, de->d_name);
		if (reldir[0])
			snprintf(relpath, sizeof(relpath), "%s/%s", reldir, de->d_name);
		else
			snprintf(relpath, sizeof(relpath), "%s", de->d_name);

		if (stat(abspath, &st) != 0)
			continue;

		if (S_ISDIR(st.st_mode)) {
			walk(abspath, relpath, prefix);
		} else if (S_ISREG(st.st_mode) && is_header(de->d_name) &&
			   !is_skipped(de->d_name)) {
			scan_file(abspath, relpath, de->d_name);
		}
	}
	closedir(d);
}

static int cmp_entry(const void *a, const void *b)
{
	const struct chip_entry *ea = a;
	const struct chip_entry *eb = b;
	int r = strcmp(ea->base, eb->base);
	if (r)
		return r;
	return strcmp(ea->rel, eb->rel);
}

/*
 * 当多个文件导出同一个基础宏时(例如某个畸形的重复定义)，保留文件名(去扩展名)
 * 与基础宏一致的那个；否则保留排序后的第一个。落选者通过清零 macro_count 标记。
 */
static void dedup(void)
{
	int i, j;
	for (i = 0; i < entry_count; i++) {
		if (entries[i].macro_count == 0)
			continue;
		for (j = i + 1; j < entry_count; j++) {
			if (entries[j].macro_count == 0)
				continue;
			if (strcmp(entries[i].base, entries[j].base) != 0)
				continue;
				/* 优先选文件名(去扩展名) == 基础宏 的那个 */
			if (strcmp(entries[j].stem, entries[j].base) == 0 &&
			    strcmp(entries[i].stem, entries[i].base) != 0) {
				entries[i] = entries[j];
			}
			entries[j].macro_count = 0;
		}
	}
}

/*
 * 输出由 CONFIG_DDR_SELECT_LIST(GPIO 选型颗粒清单)派生的宏：
 *   每款颗粒的使能宏   #define CONFIG_<chip>
 *   每款颗粒的频率宏   #define CONFIG_<chip>_MEM_FREQ <freq>
 *   顺序保持的时序清单 #define CONFIG_DDR_MATCH_LIST TIM_<chip>, ...
 *   颗粒数量           #define CONFIG_DDR_NUM <n>
 * 这些必须排在下方基于扫描的 #ifdef CONFIG_<base> 门控之前，
 * 以保证选择颗粒时序表时使能宏已可见。
 */
static void emit_sel_ddr(void)
{
#ifdef CONFIG_DDR_SELECT_LIST
	printf("/* 由 CONFIG_DDR_SELECT_LIST 派生。 */\n");
#define X(ddr_num, name, freq) \
	printf("#define CONFIG_%s\n#define CONFIG_%s_MEM_FREQ %d\n", name, name, freq);
	CONFIG_DDR_SELECT_LIST
#undef X
	printf("\n#define CONFIG_DDR_MATCH_LIST \\\n");
#define X(ddr_num, name, freq) printf("\tTIM_%s, \\\n", name);
	CONFIG_DDR_SELECT_LIST
#undef X
	printf("\n#define CONFIG_DDR_NUM %d\n\n", CONFIG_DDR_NUM);
	#endif
}

static int has_entry(const char *base)
{
	int i;

	for (i = 0; i < entry_count; i++) {
		if (entries[i].macro_count != 0 &&
		    strcmp(entries[i].base, base) == 0)
			return 1;
	}

	return 0;
}

/*
 * 全总线的两颗 X8 使用 DUAL 参数。只转换扫描树中确实存在对应 _DUAL
 * 条目的配置，避免为没有 DUAL 参数头的自定义 X8 颗粒生成无效宏。
 */
static void emit_sel_half_bus_ddr(void)
{
	int i;

	for (i = 0; i < entry_count; i++) {
		const char *base = entries[i].base;
		char dual[NAME_MAX_LEN];
		int len;

		if (entries[i].macro_count == 0 || strstr(base, "_X8_") == NULL)
			continue;
		len = snprintf(dual, sizeof(dual), "%s_DUAL", base);
		if (len < 0 || (size_t)len >= sizeof(dual) || !has_entry(dual))
			continue;

		printf("#if !defined(CONFIG_DDRC_HALF_BUS) && defined(CONFIG_%s)\n", base);
		printf("#undef CONFIG_%s\n", base);
		printf("#define CONFIG_%s\n", dual);
		printf("#endif\n\n");
	}
}

static void emit(const char *prefix)
{
	int i, m;

	printf("/*\n");
	printf(" * 由 support_ddr_chip_creator 自动生成，请勿手动编辑。\n");
	printf(" *\n");
	printf(" * 板级配置通过 CONFIG_<base>(如 CONFIG_DDR3_1G_X8_800)选择颗粒，\n");
	printf(" * 每个被选中的颗粒把自己的时序表条目贡献给 CONFIG_SUPPORT_DDR_CHIP。\n");
	printf(" */\n\n");
	printf("#ifndef __SUPPORT_DDR_CHIP_H__\n");
	printf("#define __SUPPORT_DDR_CHIP_H__\n\n");

	emit_sel_ddr();
	emit_sel_half_bus_ddr();

	for (i = 0; i < entry_count; i++) {
		struct chip_entry *e = &entries[i];
		if (e->macro_count == 0)
			continue;

		printf("#ifdef CONFIG_%s\n", e->base);
		printf("#include <%s/%s>\n", prefix, e->rel);
		printf("#define __SDC_%s", e->base);
		for (m = 0; m < e->macro_count; m++)
			printf(" %s", e->macros[m]);
		printf("\n");
		printf("#else\n");
		printf("#define __SDC_%s\n", e->base);
		printf("#endif\n\n");
	}

	printf("#define CONFIG_SUPPORT_DDR_CHIP \\\n");
	for (i = 0; i < entry_count; i++) {
		if (entries[i].macro_count == 0)
			continue;
		printf("\t__SDC_%s \\\n", entries[i].base);
	}
	printf("\n\n");

	printf("#endif /* __SUPPORT_DDR_CHIP_H__ */\n");
}

int main(int argc, char **argv)
{
	const char *root;
	const char *prefix;

	if (argc != 3) {
		fprintf(stderr, "usage: %s <scan-root> <include-prefix>\n", argv[0]);
		return 1;
	}
	root = argv[1];
	prefix = argv[2];

	walk(root, "", prefix);
	qsort(entries, entry_count, sizeof(entries[0]), cmp_entry);
	dedup();
	emit(prefix);
	return 0;
}
