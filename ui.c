/* ui.c —— 输入封装（B 负责）：全项目禁用 scanf，统一 fgets + sscanf */
#include "student.h"

void read_line(const char *tips, char *buf, int size)
{
    int ch;
    size_t len;

    if (tips != NULL) printf("%s", tips);
    if (buf == NULL || size <= 0) return;

    buf[0] = '\0';
    if (fgets(buf, size, stdin) == NULL) return;   /* EOF：返回空串，由调用方处理 */

    len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[len - 1] = '\0';                       /* 正常结尾 */
    } else {
        /* 输入超出缓冲区：吞掉本行剩余字符，防止污染下一次读取 */
        while ((ch = getchar()) != '\n' && ch != EOF) { }
    }
    len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\r') buf[len - 1] = '\0';  /* 兼容 CRLF */
}

int read_int(const char *tips, int lo, int hi)
{
    char buf[64], extra;
    int v;

    for (;;) {
        read_line(tips, buf, (int)sizeof(buf));
        if (buf[0] == '\0') return -1;             /* EOF 约定返回值 */
        if (sscanf(buf, " %d %c", &v, &extra) == 1 && v >= lo && v <= hi)
            return v;
        printf("输入无效，请输入 %d ~ %d 的整数：", lo, hi);
    }
}

float read_float(const char *tips, float lo, float hi)
{
    char buf[64], extra;
    float v;

    for (;;) {
        read_line(tips, buf, (int)sizeof(buf));
        if (buf[0] == '\0') return -1.0f;
        if (sscanf(buf, " %f %c", &v, &extra) == 1 && v >= lo && v <= hi)
            return v;
        printf("输入无效，请输入 %.1f ~ %.1f 的数字：", lo, hi);
    }
}

