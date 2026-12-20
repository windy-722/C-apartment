/* student.c —— 录入 / 列表 / 查询 / 删除（B 负责） */
#include "student.h"
#include <time.h>

static void today_str(char *buf, size_t cap)
{
    time_t t = time(NULL);
    struct tm *lt = (t == (time_t)-1) ? NULL : localtime(&t);
    if (lt == NULL) snprintf(buf, cap, "1970-01-01");
    else strftime(buf, cap, "%Y-%m-%d", lt);
}

static void calc_total(Student *s)
{
    s->total = s->math + s->c_lang + s->english;
    s->avg   = s->total / 3.0f;
}

/* 姓名/专业等含逗号会毁掉 CSV，输入层直接拒绝 */
static int bad_field(const char *v, size_t cap, const char *label)
{
    if (v[0] == '\0') {
        printf("%s不能为空，已取消。\n", label);
        return 1;
    }
    if (strchr(v, ',') != NULL) {
        printf("%s不能包含英文逗号，已取消。\n", label);
        return 1;
    }
    if (strlen(v) >= cap - 1) {
        printf("%s过长，已取消。\n", label);
        return 1;
    }
    return 0;
}

int find_by_id(const Student *a, int n, const char *id)
{
    int i;
    for (i = 0; i < n; i++)
        if (strcmp(a[i].id, id) == 0) return i;
    return -1;
}

int add_student(Student *a, int *n)
{
    Student s;

    if (*n >= MAX_STU) {
        printf("人数已满（上限 %d），无法录入。\n", MAX_STU);
        return 0;
    }

    printf("\n--- 录入学生 ---\n");
    read_line("学号: ", s.id, (int)sizeof(s.id));
    if (bad_field(s.id, sizeof(s.id), "学号")) return 0;
    if (find_by_id(a, *n, s.id) >= 0) {
        printf("学号 %s 已存在，重复学号拒收。\n", s.id);
        return 0;
    }

    read_line("姓名: ", s.name, (int)sizeof(s.name));
    if (bad_field(s.name, sizeof(s.name), "姓名")) return 0;
    read_line("性别: ", s.gender, (int)sizeof(s.gender));
    if (bad_field(s.gender, sizeof(s.gender), "性别")) return 0;
    s.age = read_int("年龄(1-120): ", 1, 120);
    read_line("专业: ", s.major, (int)sizeof(s.major));
    if (bad_field(s.major, sizeof(s.major), "专业")) return 0;
    read_line("班级: ", s.classno, (int)sizeof(s.classno));
    if (bad_field(s.classno, sizeof(s.classno), "班级")) return 0;
    read_line("学年(如 2024-2025): ", s.school_year, (int)sizeof(s.school_year));
    if (bad_field(s.school_year, sizeof(s.school_year), "学年")) return 0;

    s.math    = read_float("数学(0-100): ", 0.0f, 100.0f);
    s.c_lang  = read_float("C语言(0-100): ", 0.0f, 100.0f);
    s.english = read_float("英语(0-100): ", 0.0f, 100.0f);

    read_line("记录日期(YYYY-MM-DD，回车=今天): ", s.date, (int)sizeof(s.date));
    if (s.date[0] == '\0') today_str(s.date, sizeof(s.date));
    else if (bad_field(s.date, sizeof(s.date), "日期")) return 0;

    calc_total(&s);

    a[*n] = s;
    (*n)++;
    printf("录入完成：%s 总分 %.1f，均分 %.1f。\n", s.name, s.total, s.avg);
    return 1;
}

void list_all(const Student *a, int n)
{
    int i;
    for (i = 0; i < n; i++) {
        /* 块状多行显示：中文按字节数对齐会错位，彻底不用 %-10s */
        printf("\n[%d] 学号: %s    姓名: %s\n", i + 1, a[i].id, a[i].name);
        printf("     性别: %s    年龄: %d\n", a[i].gender, a[i].age);
        printf("     专业: %s    班级: %s\n", a[i].major, a[i].classno);
        printf("     学年: %s\n", a[i].school_year);
        printf("     成绩: 数学 %.1f / C语言 %.1f / 英语 %.1f\n",
               a[i].math, a[i].c_lang, a[i].english);
        printf("     总分: %.1f    均分: %.1f    日期: %s\n",
               a[i].total, a[i].avg, a[i].date);
    }
    printf("\n（共 %d 条）\n", n);
}

int delete_by_id(Student *a, int *n, const char *id)
{
    int idx = find_by_id(a, *n, id);
    int i;

    if (idx < 0) return 0;
    for (i = idx; i < *n - 1; i++)
        a[i] = a[i + 1];
    (*n)--;
    return 1;
}

/* 从 CSV 批量导入：按学号去重，只追加主数据里还没有的记录 */
int batch_add_csv(Student *a, int *n)
{
    static Student tmp[MAX_STU];   /* 静态区，避免大数组占栈 */
    char path[256];
    int loaded = 0, added = 0, skipped = 0, i;

    read_line("请输入要导入的 CSV 路径(回车=data/import.csv): ", path, (int)sizeof(path));
    if (path[0] == '\0') snprintf(path, sizeof(path), "%s", "data/import.csv");

    if (!load_all(path, tmp, &loaded) || loaded == 0) {
        printf("导入失败：文件不存在或没有有效记录（%s）。\n", path);
        return 0;
    }

    for (i = 0; i < loaded; i++) {
        if (*n >= MAX_STU) {
            printf("已达到系统上限 %d 条，其余 %d 条未导入。\n", MAX_STU, loaded - i);
            break;
        }
        if (find_by_id(a, *n, tmp[i].id) >= 0) { skipped++; continue; }
        a[(*n)++] = tmp[i];
        added++;
    }
    printf("批量导入完成：新增 %d 条，学号重复跳过 %d 条，当前共 %d 条。\n",
           added, skipped, *n);
    return added;
}

/* 按条件批量删除：mode 1=按学年 2=按班级 3=按学号前缀 */
int batch_del(Student *a, int *n)
{
    int mode, i, hit = 0, removed = 0, kept = 0;
    char val[64], ans[8];
    const char *tips;

    printf("\n--- 批量删除 ---\n");
    printf("删除条件：1 按学年  2 按班级  3 按学号前缀\n");
    mode = read_int("请选择[1-3]: ", 1, 3);
    if (mode == -1) return 0;

    tips = (mode == 1) ? "输入学年(如 2025-2026): "
         : (mode == 2) ? "输入班级: " : "输入学号前缀: ";
    read_line(tips, val, (int)sizeof(val));
    if (val[0] == '\0') { printf("条件为空，已取消。\n"); return 0; }

    for (i = 0; i < *n; i++) {
        const char *field = (mode == 1) ? a[i].school_year
                          : (mode == 2) ? a[i].classno : a[i].id;
        int match = (mode == 3) ? (strncmp(field, val, strlen(val)) == 0)
                                : (strcmp(field, val) == 0);
        if (match) hit++;
    }
    if (hit == 0) { printf("没有匹配的记录，未做改动。\n"); return 0; }

    printf("将删除 %d 条匹配记录，确认？(y/N): ", hit);
    read_line("", ans, (int)sizeof(ans));
    if (!(ans[0] == 'y' || ans[0] == 'Y')) { printf("已取消删除。\n"); return 0; }

    for (i = 0; i < *n; i++) {
        const char *field = (mode == 1) ? a[i].school_year
                          : (mode == 2) ? a[i].classno : a[i].id;
        int match = (mode == 3) ? (strncmp(field, val, strlen(val)) == 0)
                                : (strcmp(field, val) == 0);
        if (match) { removed++; continue; }       /* 跳过=删除 */
        if (kept != i) a[kept] = a[i];            /* 前移覆盖 */
        kept++;
    }
    *n = kept;
    printf("已批量删除 %d 条，当前共 %d 条。\n", removed, *n);
    return removed;
}

