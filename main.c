/* main.c —— 菜单循环与模块分发（组长负责） */
#include "student.h"

#ifdef _WIN32
#include <windows.h>
#include <direct.h>
#endif

/* 全局存储：静态区，避免大数组放栈上；通过指针传给各模块 */
static Student g_stu[MAX_STU];
static Student g_sorted[MAX_STU];
static int     g_n = 0;

static void print_menu(void)
{
    printf("\n========== 学生管理系统 ==========\n");
    printf("  0 载入样例数据    1 录入学生    2 显示全部    3 按学号查询\n");
    printf("  4 删除学生        5 按总分排序  6 成绩统计    7 生成网页报告\n");
    printf("  8 保存到文件      9 退出\n");
    printf(" 10 批量导入CSV    11 批量删除(按学年/班级/学号前缀)\n");
    printf("----------------------------------\n");
}

int main(void)
{
    int choice = 0;
    int running = 1;

#ifdef _WIN32
    /* 统一 UTF-8 控制台，配合 UTF-8 源文件与 HTML 的 meta charset */
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
    _mkdir("data");
#endif

    if (load_all(DATA_PATH, g_stu, &g_n))
        printf("已加载 %d 条学生（%s）。\n", g_n, DATA_PATH);
    else
        printf("已加载 0 条学生（%s 不存在或为空，空文件不崩）。\n", DATA_PATH);

    while (running) {
        print_menu();
        choice = read_int("请选择 [0-11]: ", 0, 11);
        if (choice == -1) choice = 9;   /* 输入流结束：按退出处理 */

        switch (choice) {
        case 0:
            load_demo(g_stu, &g_n);
            break;
        case 1:
            if (add_student(g_stu, &g_n))
                printf("录入成功，当前共 %d 条。\n", g_n);
            break;
        case 2:
            if (g_n == 0) printf("暂无学生数据。\n");
            else list_all(g_stu, g_n);
            break;
        case 3: {
            char id[64];
            int idx;
            read_line("输入要查询的学号: ", id, (int)sizeof(id));
            idx = find_by_id(g_stu, g_n, id);
            if (idx >= 0) list_all(&g_stu[idx], 1);
            else printf("未找到学号为 %s 的学生。\n", id);
            break;
        }
        case 4: {
            char id[64], ans[8];
            int idx;
            read_line("输入要删除的学号: ", id, (int)sizeof(id));
            idx = find_by_id(g_stu, g_n, id);
            if (idx < 0) {
                printf("未找到学号为 %s 的学生，未做任何改动。\n", id);
                break;
            }
            list_all(&g_stu[idx], 1);
            read_line("确认删除该学生？(y/N): ", ans, (int)sizeof(ans));
            if (ans[0] == 'y' || ans[0] == 'Y') {
                if (delete_by_id(g_stu, &g_n, id))
                    printf("已删除，当前共 %d 条。\n", g_n);
            } else {
                printf("已取消删除。\n");
            }
            break;
        }
        case 5:
            if (g_n == 0) printf("暂无学生数据。\n");
            else {
                sort_by_total(g_stu, g_n, g_sorted);
                printf("按总分降序排列（同分按学号升序）：\n");
                list_all(g_sorted, g_n);
            }
            break;
        case 6:
            show_stats(g_stu, g_n);
            break;
        case 7:
            if (gen_html(g_stu, g_n, "report.html"))
                printf("已生成 report.html，用浏览器打开即可查看。\n");
            else
                printf("生成 report.html 失败，请检查目录写权限。\n");
            break;
        case 8:
            if (save_all(DATA_PATH, g_stu, g_n))
                printf("已保存 %d 条学生到 %s。\n", g_n, DATA_PATH);
            else
                printf("保存失败，请检查 data 目录是否存在。\n");
            break;
        case 10:
            batch_add_csv(g_stu, &g_n);
            break;
        case 11:
            batch_del(g_stu, &g_n);
            break;
        case 9:
            if (save_all(DATA_PATH, g_stu, g_n))
                printf("已自动保存 %d 条学生到 %s。\n", g_n, DATA_PATH);
            else
                printf("警告：退出时自动保存失败。\n");
            printf("再见！\n");
            running = 0;
            break;
        default:
            break;
        }
    }
    return 0;
}

