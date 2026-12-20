/* query.c —— 排序、统计、样例数据（C 负责） */
#include "student.h"

static int cmp_by_total(const void *p1, const void *p2)
{
    const Student *a = (const Student *)p1;
    const Student *b = (const Student *)p2;

    if (a->total < b->total) return 1;    /* 降序 */
    if (a->total > b->total) return -1;
    return strcmp(a->id, b->id);          /* 同分按学号升序，结果稳定可复现 */
}

void sort_by_total(const Student *in, int n, Student *out)
{
    if (n <= 0) return;
    if (in != out) memcpy(out, in, (size_t)n * sizeof(Student));
    qsort(out, (size_t)n, sizeof(Student), cmp_by_total);
}

void show_stats(const Student *a, int n)
{
    int i, pass = 0, seg[5] = {0};
    float sum = 0.0f, hi, lo;

    printf("\n========== 成绩统计 ==========\n");
    if (n <= 0) {
        printf("暂无数据，无法统计。\n");
        return;
    }

    hi = lo = a[0].total;
    for (i = 0; i < n; i++) {
        int k;
        sum += a[i].avg;
        if (a[i].total > hi) hi = a[i].total;
        if (a[i].total < lo) lo = a[i].total;
        if (a[i].avg >= 60.0f) pass++;
        if      (a[i].avg < 60.0f) k = 0;
        else if (a[i].avg < 70.0f) k = 1;
        else if (a[i].avg < 80.0f) k = 2;
        else if (a[i].avg < 90.0f) k = 3;
        else                       k = 4;
        seg[k]++;
    }

    printf("统计口径：平均分 = 三科均分；及格 = 平均分 >= 60；分数段按平均分划分。\n");
    printf("  1. 人数      : %d\n", n);
    printf("  2. 平均分    : %.2f\n", sum / n);
    printf("  3. 最高总分  : %.1f\n", hi);
    printf("  4. 最低总分  : %.1f\n", lo);
    printf("  5. 及格率    : %d/%d = %.1f%%\n", pass, n, pass * 100.0f / n);
    printf("  6. 分数段人数: <60:%d  60-69:%d  70-79:%d  80-89:%d  90+:%d\n",
           seg[0], seg[1], seg[2], seg[3], seg[4]);
}

void load_demo(Student *a, int *n)
{
    /* 60 名学生 × 3 个学年 = 180 条记录；同一学年的日期集中在 6 月上中旬 */
    static const char *surname[] = {
        "张", "李", "王", "刘", "陈", "杨", "赵", "黄", "周", "吴",
        "徐", "孙", "马", "朱", "胡", "郭", "何", "林", "高", "罗"
    };
    static const char *given[] = {
        "伟", "娜", "强", "敏", "杰", "静", "磊", "丽", "涛", "芳",
        "明", "超", "霞", "平", "刚", "桂英", "文博", "思远", "雨欣", "浩然"
    };
    static const char *major[] = {
        "计算机科学与技术", "软件工程", "电子信息工程", "人工智能",
        "数据科学与大数据技术", "网络工程", "自动化", "计算机科学与技术"
    };
    static const char *classno[] = {
        "计科2301", "软工2302", "电信2301", "智能2301",
        "数据2301", "网工2302", "自动化2301", "计科2302"
    };
    static const char *year_tag[3] = {"2023-2024", "2024-2025", "2025-2026"};
    static const int year_num[3] = {2024, 2025, 2026};
    static const char *year_suffix[3] = {"24", "25", "26"};
    const int students = 60;
    const int years = 3;
    int i, y, k = 0;

    for (i = 0; i < students; i++) {
        for (y = 0; y < years; y++) {
            int bm = 50 + (i * 17) % 46;
            int bc = 45 + (i * 23) % 51;
            int be = 48 + (i * 29) % 49;
            int m = bm + y * 4;
            int c = bc + y * 3;
            int e = be + y * 5;
            int day = 5 + ((i * 7 + y) % 21);   /* 5 ~ 25，同年相近 */

            if (m > 100) m = 100;
            if (c > 100) c = 100;
            if (e > 100) e = 100;

            /* 学号前缀与 23 级班级、2023 入学学年一致；后缀为该学年的结束年份 */
            snprintf(a[k].id, sizeof(a[k].id), "2023%04d-%s", i + 1, year_suffix[y]);
            snprintf(a[k].name, sizeof(a[k].name), "%s%s",
                     surname[i % 20], given[(i * 7) % 20]);
            snprintf(a[k].gender, sizeof(a[k].gender), "%s", (i % 2) ? "女" : "男");
            a[k].age = 18 + (i % 5) + y;
            snprintf(a[k].major, sizeof(a[k].major), "%s", major[i % 8]);
            snprintf(a[k].classno, sizeof(a[k].classno), "%s", classno[i % 8]);
            snprintf(a[k].school_year, sizeof(a[k].school_year), "%s", year_tag[y]);
            snprintf(a[k].date, sizeof(a[k].date), "%d-06-%02d", year_num[y], day);
            a[k].math    = (float)m;
            a[k].c_lang  = (float)c;
            a[k].english = (float)e;
            a[k].total   = a[k].math + a[k].c_lang + a[k].english;
            a[k].avg     = a[k].total / 3.0f;
            k++;
        }
    }
    *n = k;
    printf("已载入 %d 条样例数据（60 人 × 3 学年，覆盖当前内存数据）。\n", k);
}

