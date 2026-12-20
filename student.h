/* student.h —— 全组唯一契约，P1 冻结（组长维护） */
#ifndef STUDENT_H
#define STUDENT_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_STU   300
#define DATA_PATH "data/students.csv"

typedef struct {
    char  id[16];
    char  name[32];
    char  gender[8];
    int   age;
    char  major[32];
    char  classno[16];
    char  school_year[16];  /* 学年，如 2024-2025 */
    float math, c_lang, english;
    float total, avg;       /* 录入时算好，展示直接用 */
    char  date[16];         /* 记录日期 YYYY-MM-DD，用于时间段查询 */
} Student;

/* 输入封装 —— B: ui.c */
void  read_line (const char *tips, char *buf, int size);
int   read_int  (const char *tips, int lo, int hi);
float read_float(const char *tips, float lo, float hi);

/* 存储 —— C: storage.c */
int   load_all(const char *path, Student *a, int *n);
int   save_all(const char *path, const Student *a, int n);

/* 业务 —— B: student.c */
int   add_student     (Student *a, int *n);
void  list_all        (const Student *a, int n);
int   find_by_id      (const Student *a, int n, const char *id);
int   delete_by_id    (Student *a, int *n, const char *id);
int   batch_add_csv   (Student *a, int *n);   /* 从 CSV 批量导入，按学号去重追加 */
int   batch_del       (Student *a, int *n);   /* 按学年/班级/学号前缀条件批量删除 */

/* 查询统计 —— C: query.c */
void  sort_by_total(const Student *in, int n, Student *out);
void  show_stats   (const Student *a, int n);
void  load_demo    (Student *a, int *n);

/* 展示 —— D: report.c */
int   gen_html     (const Student *a, int n, const char *outpath);
#endif

