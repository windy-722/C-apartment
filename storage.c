/* storage.c —— CSV 持久化（C 负责） */
#include "student.h"

/* 字段顺序固定：
   id,name,gender,age,major,classno,school_year,math,c_lang,english,total,avg,date
   兼容旧版 11/12 字段 CSV：缺 school_year 时置空字符串 */
static int split_csv(char *line, char *field[], int max)
{
    int cnt = 0;
    char *p = line;

    field[cnt++] = p;
    while (*p && cnt < max) {
        if (*p == ',') {
            *p = '\0';
            field[cnt++] = p + 1;
        }
        p++;
    }
    return cnt;
}

int load_all(const char *path, Student *a, int *n)
{
    FILE *fp = fopen(path, "r");
    char line[1024];
    int loaded = 0;
    int newfmt = 0;

    if (fp == NULL) { if (n) *n = 0; return 0; }

    while (fgets(line, (int)sizeof(line), fp) != NULL && loaded < MAX_STU) {
        char *f[20];
        int cnt;
        size_t len = strlen(line);
        Student s;

        /* 容忍 UTF-8 BOM */
        if (loaded == 0 && len >= 3 &&
            (unsigned char)line[0] == 0xEF &&
            (unsigned char)line[1] == 0xBB &&
            (unsigned char)line[2] == 0xBF) {
            memmove(line, line + 3, strlen(line + 3) + 1);
            len = strlen(line);
        }

        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
            line[--len] = '\0';
        if (len == 0) continue;

        cnt = split_csv(line, f, 20);
        if (cnt < 11) continue;

        if (loaded == 0 && strcmp(f[0], "id") == 0) {
            newfmt = (cnt >= 13 && strcmp(f[6], "school_year") == 0);
            continue;                                  /* 跳过表头 */
        }

        memset(&s, 0, sizeof(s));
        if (newfmt || cnt >= 13) {
            snprintf(s.school_year, sizeof(s.school_year), "%s", f[6]);
            s.math    = (float)atof(f[7]);
            s.c_lang  = (float)atof(f[8]);
            s.english = (float)atof(f[9]);
            if (cnt >= 13) snprintf(s.date, sizeof(s.date), "%s", f[12]);
        } else {
            s.math    = (float)atof(f[6]);
            s.c_lang  = (float)atof(f[7]);
            s.english = (float)atof(f[8]);
            if (cnt >= 12) snprintf(s.date, sizeof(s.date), "%s", f[11]);
        }

        snprintf(s.id,      sizeof(s.id),      "%s", f[0]);
        snprintf(s.name,    sizeof(s.name),    "%s", f[1]);
        snprintf(s.gender,  sizeof(s.gender),  "%s", f[2]);
        s.age = atoi(f[3]);
        snprintf(s.major,   sizeof(s.major),   "%s", f[4]);
        snprintf(s.classno, sizeof(s.classno), "%s", f[5]);

        /* 总分均分重算，避免 CSV 被手工改动后展示数据不一致 */
        s.total = s.math + s.c_lang + s.english;
        s.avg   = s.total / 3.0f;

        a[loaded++] = s;
    }
    fclose(fp);
    if (n) *n = loaded;
    return loaded;
}

int save_all(const char *path, const Student *a, int n)
{
    FILE *fp = fopen(path, "w");
    int i;

    if (fp == NULL) return 0;
    fprintf(fp, "id,name,gender,age,major,classno,school_year,"
                "math,c_lang,english,total,avg,date\n");
    for (i = 0; i < n; i++) {
        fprintf(fp, "%s,%s,%s,%d,%s,%s,%s,%.1f,%.1f,%.1f,%.1f,%.1f,%s\n",
                a[i].id, a[i].name, a[i].gender, a[i].age,
                a[i].major, a[i].classno, a[i].school_year,
                a[i].math, a[i].c_lang, a[i].english,
                a[i].total, a[i].avg, a[i].date);
    }
    return fclose(fp) == 0;
}

