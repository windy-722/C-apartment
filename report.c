/* report.c —— 交互式单文件网页（D 负责；多学年成绩，数据来自云数据库，跨用户同步） */
#include "student.h"

/* JSON 字符串转义：数据直接写进 <script>，必须保证合法 JSON */
static void json_str(const char *s, FILE *fp)
{
    const unsigned char *p = (const unsigned char *)s;

    while (*p) {
        switch (*p) {
        case '\\': fputs("\\\\", fp); break;
        case '"':  fputs("\\\"", fp); break;
        case '\n': fputs("\\n", fp); break;
        case '\r': fputs("\\r", fp); break;
        case '\t': fputs("\\t", fp); break;
        default:
            if (*p < 0x20) fprintf(fp, "\\u%04x", (unsigned)*p);
            else fputc((int)*p, fp);
            break;
        }
        p++;
    }
}

int gen_html(const Student *a, int n, const char *outpath)
{
    FILE *fp;
    static Student sorted[MAX_STU];
    int i;

    if (outpath == NULL) outpath = "report.html";
    fp = fopen(outpath, "w");
    if (fp == NULL) return 0;

    sort_by_total(a, n, sorted);

    /* ---------- 页面骨架与样式 ---------- */
    fputs("<!DOCTYPE html>\n<html lang=\"zh-CN\">\n<head>\n", fp);
    fputs("<meta charset=\"UTF-8\">\n", fp);
    fputs("<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">\n", fp);
    fputs("<meta http-equiv=\"Cache-Control\" content=\"no-cache, no-store, must-revalidate\">\n", fp);
    fputs("<meta http-equiv=\"Pragma\" content=\"no-cache\">\n", fp);
    fputs("<meta http-equiv=\"Expires\" content=\"0\">\n", fp);
    fputs("<title>学生成绩管理 · 三学年档案</title>\n<style>\n", fp);
    fputs(":root{--bg:#f5f7ff;--card:#fff;--ink:#1e293b;--muted:#64748b;--line:#e2e8f0;--brand:#4f46e5;--brand2:#7c3aed}\n", fp);
    fputs("*{box-sizing:border-box}[hidden]{display:none!important}.col-hidden{display:none!important}\n", fp);
    fputs("body{margin:0;background:radial-gradient(1200px 400px at 10% -10%,#e0e7ff,transparent),var(--bg);"
          "color:var(--ink);font-family:system-ui,-apple-system,'Segoe UI','PingFang SC',sans-serif;line-height:1.55}\n", fp);
    fputs(".hero{background:linear-gradient(135deg,#4338ca,#7c3aed 55%,#2563eb);color:#fff;"
          "padding:32px 20px 46px;text-align:center;position:relative;overflow:hidden}\n", fp);
    fputs(".hero:after{content:'';position:absolute;width:260px;height:260px;border-radius:50%;"
          "background:rgba(255,255,255,.08);right:-60px;top:-120px}\n", fp);
    fputs(".hero h1{margin:0;font-size:29px;letter-spacing:2px;position:relative}\n", fp);
    fputs(".wrap{max-width:1220px;margin:-24px auto 0;padding:0 24px 34px;position:relative}\n", fp);
    fputs(".cards{display:grid;grid-template-columns:repeat(4,1fr);gap:16px;margin-bottom:20px}\n", fp);
    fputs(".card{background:var(--card);border-radius:14px;padding:18px 16px;text-align:center;"
          "box-shadow:0 8px 24px rgba(30,41,59,.07);border-top:4px solid var(--brand)}\n", fp);
    fputs(".card:nth-child(2){border-top-color:#0ea5e9}.card:nth-child(3){border-top-color:#f59e0b}"
          ".card:nth-child(4){border-top-color:#10b981}.card:nth-child(5){border-top-color:#f43f5e}"
          ".card:nth-child(6){border-top-color:#14b8a6}.card:nth-child(7){border-top-color:#8b5cf6}"
          ".card:nth-child(8){border-top-color:#64748b}\n", fp);
    fputs(".card-label{font-size:13px;color:var(--muted)}.card-value{font-size:30px;font-weight:750;color:var(--brand)}\n", fp);
    fputs(".panel{background:var(--card);border:1px solid rgba(226,232,240,.9);border-radius:14px;"
          "padding:20px 22px;margin-bottom:20px;box-shadow:0 8px 24px rgba(30,41,59,.06)}\n", fp);
    fputs(".panel h2{margin:0 0 14px;font-size:18px;display:flex;align-items:center;gap:9px}\n", fp);
    fputs(".panel h2:before{content:'';width:5px;height:19px;border-radius:4px;background:linear-gradient(180deg,#4f46e5,#7c3aed)}\n", fp);
    fputs(".toolbar{display:flex;flex-wrap:wrap;gap:10px;align-items:center;position:sticky;top:0;z-index:6;"
          "background:rgba(255,255,255,.96);backdrop-filter:blur(6px);padding:10px 0 14px;margin:-6px 0 8px}\n", fp);
    fputs(".group{display:flex;gap:7px;align-items:center;background:#f8fafc;border:1px solid var(--line);"
          "border-radius:11px;padding:4px 8px}\n", fp);
    fputs("input,select,button{font:inherit;border:1px solid #cbd5e1;border-radius:9px;padding:8px 10px;background:#fff;color:var(--ink)}\n", fp);
    fputs("input:focus,select:focus{outline:2px solid #c7d2fe;border-color:var(--brand)}\n", fp);
    fputs("#q{flex:1;min-width:190px}button{cursor:pointer;font-weight:600;transition:transform .12s,box-shadow .12s}\n", fp);
    fputs("button:hover{transform:translateY(-1px);box-shadow:0 4px 12px rgba(79,70,229,.18)}\n", fp);
    fputs(".primary{background:linear-gradient(135deg,#4f46e5,#2563eb);color:#fff;border-color:transparent}\n", fp);
    fputs(".ghost{background:#f1f5f9}.danger{background:#fee2e2;color:#b91c1c;border-color:#fecaca}\n", fp);
    fputs(".mini{padding:4px 9px;font-size:12px;border-radius:7px;margin-right:5px}\n", fp);
    fputs(".hint{font-size:12px;color:var(--muted);margin:2px 0 10px}\n", fp);
    fputs(".panel-head{display:flex;align-items:center;justify-content:space-between;gap:10px;margin-bottom:10px}\n", fp);
    fputs(".panel-head h2{margin:0;cursor:pointer}\n", fp);
    fputs(".toggle{padding:6px 12px;font-size:13px;white-space:nowrap;border-color:#c7d2fe;color:var(--brand)}\n", fp);
    fputs(".sortlab{font-size:12px;color:var(--muted);white-space:nowrap}\n", fp);
    fputs(".sync{font-size:12px;font-weight:600;color:#047857;background:#ecfdf5;border:1px solid #a7f3d0;"
          "border-radius:999px;padding:4px 10px;margin-left:auto;white-space:nowrap}\n", fp);
    fputs(".sync.err{color:#b91c1c;background:#fef2f2;border-color:#fecaca}\n", fp);
    fputs("table{width:100%;border-collapse:separate;border-spacing:0;font-size:13px}\n", fp);
    fputs(".table-wrap{max-height:560px;overflow:auto;border:1px solid var(--line);border-radius:12px}\n", fp);
    fputs(".table-wrap.expanded{max-height:none;overflow:visible}\n", fp);
    fputs(".table-foot{display:flex;justify-content:center;align-items:center;gap:10px;flex-wrap:wrap;margin-top:12px}\n", fp);
    fputs(".pager{display:flex;gap:6px;align-items:center;flex-wrap:wrap;font-size:13px}\n", fp);
    fputs(".pager button{padding:5px 10px;font-size:12px;border-radius:8px}\n", fp);
    fputs(".pager button.cur{background:linear-gradient(135deg,#4f46e5,#2563eb);color:#fff;border-color:transparent}\n", fp);
    fputs(".pager button:disabled{opacity:.45;cursor:not-allowed;transform:none;box-shadow:none}\n", fp);
    fputs(".pager .page-info{color:var(--muted);margin-right:4px;white-space:nowrap}\n", fp);
    fputs("th{background:#eef2ff;color:#3730a3;text-align:left;cursor:pointer;user-select:none;white-space:nowrap;"
          "position:sticky;top:0;z-index:3;border-bottom:1px solid #dbe3ff;box-shadow:0 1px 0 #dbe3ff}\n", fp);
    fputs("th:first-child{border-radius:9px 0 0 0}th:last-child{border-radius:0 9px 0 0}\n", fp);
    fputs("th:hover{background:#dbeafe}th,td{padding:10px 11px}\n", fp);
    fputs("tbody tr:nth-child(even) td{background:#fafbff}tbody tr:hover td{background:#eef2ff}\n", fp);
    fputs("td{border-bottom:1px solid #eef2f7}.empty{text-align:center;color:#94a3b8;padding:30px}\n", fp);
    fputs(".badge{display:inline-block;padding:2px 9px;border-radius:999px;font-size:12px;font-weight:600}\n", fp);
    fputs(".badge.ok{background:#dcfce7;color:#166534}.badge.warn{background:#fef3c7;color:#92400e}"
          ".badge.bad{background:#fee2e2;color:#991b1b}\n", fp);
    fputs(".year-tag{display:inline-block;padding:2px 8px;border-radius:6px;background:#ede9fe;color:#5b21b6;font-size:12px}\n", fp);
    fputs(".bars{display:flex;flex-direction:column;gap:11px}\n", fp);
    fputs(".bar-row{display:grid;grid-template-columns:64px 1fr 104px;gap:12px;align-items:center}\n", fp);
    fputs(".bar-label{font-size:13px;color:var(--muted);text-align:right;font-weight:600}\n", fp);
    fputs(".bar-track{height:22px;background:#eef2f7;border-radius:999px;overflow:hidden}\n", fp);
    fputs(".bar-fill{display:block;height:100%;min-width:2px;border-radius:999px;transition:width .5s cubic-bezier(.2,.8,.2,1)}\n", fp);
    fputs(".bar-count{font-size:12px;color:var(--muted);text-align:right}\n", fp);
    fputs("#yearStack .bar-row{grid-template-columns:80px 1fr 96px}\n", fp);
    fputs("#majorRank .bar-row{grid-template-columns:108px 1fr 110px}\n", fp);
    fputs("@media(max-width:560px){#yearStack .bar-row{grid-template-columns:66px 1fr 74px}"
          "#majorRank .bar-row{grid-template-columns:88px 1fr 84px}}\n", fp);
    fputs(".stat-grid{display:grid;grid-template-columns:repeat(3,1fr);gap:14px}\n", fp);
    fputs(".stat-box{background:#f8fafc;border:1px solid var(--line);border-radius:12px;padding:14px 12px;text-align:center}\n", fp);
    fputs(".stat-box .v{font-size:23px;font-weight:750;color:var(--brand)}\n", fp);
    fputs(".stat-box .l{font-size:12px;color:var(--muted);margin-top:3px}\n", fp);
    fputs(".stat-box .sub{font-size:11px;color:#94a3b8;margin-top:4px}\n", fp);
    fputs(".gender{display:flex;height:34px;border-radius:999px;overflow:hidden;margin-top:6px}\n", fp);
    fputs(".gender span{display:flex;align-items:center;justify-content:center;color:#fff;font-size:12px;font-weight:700;min-width:0}\n", fp);
    fputs(".glegend{display:flex;gap:20px;flex-wrap:wrap;font-size:12px;color:var(--muted);margin-top:10px}\n", fp);
    fputs(".glegend b{display:inline-block;width:11px;height:11px;border-radius:3px;margin-right:5px;vertical-align:-1px}\n", fp);
    fputs(".trend3{display:flex;justify-content:space-around;gap:18px;align-items:flex-end;height:210px;padding:8px 0 0}\n", fp);
    fputs(".tg-col{flex:1;display:flex;flex-direction:column;align-items:center;gap:8px;justify-content:flex-end}\n", fp);
    fputs(".tg-group{display:flex;align-items:flex-end;gap:4px;height:150px}\n", fp);
    fputs(".tg-bar{width:16px;border-radius:5px 5px 0 0;min-height:2px;position:relative}\n", fp);
    fputs(".tg-bar i{position:absolute;top:-15px;left:50%;transform:translateX(-50%);font-size:10px;"
          "color:var(--muted);font-style:normal;white-space:nowrap}\n", fp);
    fputs(".tg-cap{font-size:13px;font-weight:600;color:var(--ink)}\n", fp);
    fputs(".tg-sub{font-size:11px;color:var(--muted)}\n", fp);
    fputs(".stack{display:flex;height:26px;border-radius:7px;overflow:hidden;margin:3px 0}\n", fp);
    fputs(".stack i{display:block;height:100%;min-width:0}\n", fp);
    fputs(".seglegend{display:flex;gap:16px;flex-wrap:wrap;font-size:12px;color:var(--muted);margin-top:8px}\n", fp);
    fputs(".seglegend b{display:inline-block;width:11px;height:11px;border-radius:3px;margin-right:5px;vertical-align:-1px}\n", fp);
    fputs(".modal{position:fixed;inset:0;background:rgba(15,23,42,.45);backdrop-filter:blur(3px);"
          "display:flex;align-items:center;justify-content:center;z-index:20}\n", fp);
    fputs(".modal-card{background:#fff;border-radius:16px;padding:24px 26px;width:min(720px,92vw);"
          "max-height:88vh;overflow:auto;box-shadow:0 24px 60px rgba(15,23,42,.28)}\n", fp);
    fputs(".modal-card h2{margin:0 0 18px;font-size:20px}\n", fp);
    fputs(".form-grid{display:grid;grid-template-columns:repeat(4,1fr);gap:13px;margin-bottom:18px}\n", fp);
    fputs(".form-grid label{font-size:13px;color:var(--muted);display:flex;flex-direction:column;gap:5px}\n", fp);
    fputs(".form-actions{display:flex;justify-content:flex-end;gap:10px}\n", fp);
    fputs(".detail-line{padding:7px 0;border-bottom:1px dashed var(--line)}\n", fp);
    fputs(".batch-note{font-size:12px;color:var(--muted);margin:0 0 10px;line-height:1.7}\n", fp);
    fputs(".batch-note code{background:#eef2ff;color:#4338ca;padding:1px 5px;border-radius:5px}\n", fp);
    fputs("#batchText{width:100%;height:170px;resize:vertical;font-family:ui-monospace,Consolas,monospace;"
          "font-size:12px;padding:10px;line-height:1.5}\n", fp);
    fputs(".batch-cond{display:flex;gap:10px;align-items:center;flex-wrap:wrap;margin-bottom:12px}\n", fp);
    fputs(".tabs{display:flex;gap:4px;border-bottom:1px solid var(--line);margin-bottom:18px;overflow-x:auto;"
          "background:var(--card);border-radius:12px 12px 0 0;padding:8px 12px 0;box-shadow:0 6px 20px rgba(30,41,59,.07)}\n", fp);
    fputs(".tab{padding:10px 20px;border:0;border-bottom:3px solid transparent;background:transparent;border-radius:0;"
          "color:var(--muted);font-size:14px;white-space:nowrap}\n", fp);
    fputs(".tab:hover{transform:none;box-shadow:none;color:var(--brand)}\n", fp);
    fputs(".tab.active{color:var(--brand);border-bottom-color:var(--brand);font-weight:700}\n", fp);
    fputs(".cols-grid{display:grid;grid-template-columns:repeat(3,1fr);gap:10px 14px;margin-bottom:16px}\n", fp);
    fputs(".cols-grid label{display:flex;align-items:center;gap:7px;font-size:13px;cursor:pointer}\n", fp);
    fputs(".cols-grid input{width:16px;height:16px}\n", fp);
    fputs(".trend{display:flex;align-items:flex-end;justify-content:space-around;gap:16px;height:220px;padding:10px 0}\n", fp);
    fputs(".trend-col{flex:1;display:flex;flex-direction:column;align-items:center;gap:6px;justify-content:flex-end}\n", fp);
    fputs(".trend-bar{width:100%;max-width:64px;border-radius:8px 8px 0 0;min-height:2px;transition:height .5s}\n", fp);
    fputs(".trend-val{font-size:13px;font-weight:700}.trend-lab{font-size:12px;color:var(--muted)}\n", fp);
    fputs("@media(max-width:900px){.cards{grid-template-columns:repeat(2,1fr)}.form-grid{grid-template-columns:repeat(2,1fr)}"
          "table{font-size:12px}.sync{margin-left:0}.bar-row{grid-template-columns:52px 1fr 82px}}\n", fp);
    fputs("@media(max-width:560px){.cards{grid-template-columns:1fr}.form-grid{grid-template-columns:1fr}"
          ".bar-row{grid-template-columns:48px 1fr 70px}"
          ".time-group{flex-wrap:wrap}.time-group input[type=date]{flex:1;min-width:125px}"
          ".tabs{gap:0}.tab{padding:9px 12px;font-size:13px}.cols-grid{grid-template-columns:repeat(2,1fr)}}\n", fp);
    fputs("</style>\n</head>\n<body>\n", fp);

    fputs("<header class=\"hero\"><h1>学生成绩管理</h1></header>\n", fp);
    fputs("<main class=\"wrap\">\n", fp);
    fputs("<div class=\"tabs\">\n", fp);
    fputs("<button class=\"tab active\" data-tab=\"dash\">数据看板</button>\n", fp);
    fputs("<button class=\"tab\" data-tab=\"table\">成绩明细</button>\n", fp);
    fputs("<button class=\"tab\" data-tab=\"trend\">趋势分析</button>\n", fp);
    fputs("</div>\n", fp);

    /* 标签页一：数据看板（统计卡片 + 分数段分布，纯图表，与数据分离） */
    fputs("<div class=\"tabpage\" id=\"page-dash\">\n<section class=\"cards\">\n", fp);
    fputs("<div class=\"card\"><div class=\"card-label\">当前记录</div><div class=\"card-value\" id=\"statN\">0</div></div>\n", fp);
    fputs("<div class=\"card\"><div class=\"card-label\">平均均分</div><div class=\"card-value\" id=\"statAvg\">0</div></div>\n", fp);
    fputs("<div class=\"card\"><div class=\"card-label\">最高总分</div><div class=\"card-value\" id=\"statMax\">0</div></div>\n", fp);
    fputs("<div class=\"card\"><div class=\"card-label\">及格率</div><div class=\"card-value\" id=\"statPass\">0</div></div>\n", fp);
    fputs("<div class=\"card\"><div class=\"card-label\">最低总分</div><div class=\"card-value\" id=\"statMin\">0</div></div>\n", fp);
    fputs("<div class=\"card\"><div class=\"card-label\">总分中位数</div><div class=\"card-value\" id=\"statMed\">0</div></div>\n", fp);
    fputs("<div class=\"card\"><div class=\"card-label\">优秀率（≥90）</div><div class=\"card-value\" id=\"statExc\">0</div></div>\n", fp);
    fputs("<div class=\"card\"><div class=\"card-label\">男 / 女人数</div><div class=\"card-value\" id=\"statGender\">0</div></div>\n", fp);
    fputs("</section>\n", fp);
    fputs("<section class=\"panel\"><h2>三科平均分对比</h2><div class=\"stat-grid\" id=\"subjectBoxes\"></div></section>\n", fp);
    fputs("<section class=\"panel\"><h2>男女生比例</h2><div class=\"gender\" id=\"genderBar\"></div>"
          "<div class=\"glegend\" id=\"genderLegend\"></div></section>\n", fp);
    fputs("<section class=\"panel\"><h2>分数段人员分布</h2><div class=\"bars\" id=\"bars\"></div></section>\n", fp);
    fputs("</div>\n", fp);

    /* 标签页二：成绩明细（工具栏 + 表格 + 分页） */
    fputs("<div class=\"tabpage\" id=\"page-table\" hidden>\n", fp);
    fputs("<section class=\"panel\"><div class=\"panel-head\"><h2 id=\"tableTitle\" title=\"点击展开或收起列表\">学生成绩档案</h2>"
          "<button id=\"btnToggle\" class=\"ghost toggle\">展开全部 ↓</button></div>\n<div class=\"toolbar\">\n", fp);
    fputs("<input id=\"q\" placeholder=\"搜索学号 / 姓名 / 专业 / 班级 / 学年 / 日期\">\n", fp);
    fputs("<div class=\"group\"><select id=\"year\"><option value=\"all\">全部学年</option>"
          "<option value=\"2023-2024\">2023-2024</option><option value=\"2024-2025\">2024-2025</option>"
          "<option value=\"2025-2026\">2025-2026</option></select></div>\n", fp);
    fputs("<div class=\"group\"><select id=\"band\"><option value=\"all\">全部分数段</option><option value=\"lt60\">&lt;60</option>"
          "<option value=\"b60\">60-69</option><option value=\"b70\">70-79</option>"
          "<option value=\"b80\">80-89</option><option value=\"b90\">90+</option></select></div>\n", fp);
    fputs("<div class=\"group\"><span class=\"sortlab\">排序</span><select id=\"sortKey\">"
          "<option value=\"total\">总分</option><option value=\"id\">学号</option>"
          "<option value=\"math\">数学</option><option value=\"c_lang\">C语言</option>"
          "<option value=\"english\">英语</option><option value=\"avg\">均分</option>"
          "<option value=\"school_year\">学年</option><option value=\"date\">日期</option>"
          "<option value=\"name\">姓名</option><option value=\"major\">专业</option>"
          "<option value=\"classno\">班级</option><option value=\"gender\">性别</option></select>"
          "<select id=\"sortDir\"><option value=\"desc\">降序</option><option value=\"asc\">升序</option></select></div>\n", fp);
    fputs("<div class=\"group time-group\"><select id=\"period\"><option value=\"all\">全部时间</option><option value=\"month\">本月</option>"
          "<option value=\"m1\">近1个月</option><option value=\"m3\">近3个月</option>"
          "<option value=\"custom\">自定义</option></select>"
          "<span id=\"dateRange\" hidden style=\"display:flex;gap:6px;align-items:center;flex-wrap:wrap\">"
          "<input type=\"date\" id=\"dateFrom\"><span>至</span><input type=\"date\" id=\"dateTo\"></span></div>\n", fp);
    fputs("<button id=\"btnAdd\" class=\"primary\">+ 新增</button>\n", fp);
    fputs("<button id=\"btnBatchAdd\" class=\"ghost\">批量新增</button>\n", fp);
    fputs("<button id=\"btnBatchDel\" class=\"danger\">批量删除</button>\n", fp);
    fputs("<button id=\"btnCols\" class=\"ghost\">列设置</button>\n", fp);
    fputs("<button id=\"btnExport\" class=\"ghost\">导出 CSV</button>\n", fp);
    fputs("<button id=\"btnRefresh\" class=\"ghost\">刷新云端</button>\n", fp);
    fputs("<button id=\"btnResetFilter\" class=\"ghost\">清除筛选</button>\n", fp);
    fputs("<span id=\"syncState\" class=\"sync\">连接云端…</span>\n</div>\n", fp);
    fputs("<div class=\"hint\" id=\"cntHint\"></div>\n", fp);
    fputs("<div class=\"hint\">默认只显示前 12 条，展开后每页 20 条可翻页 · 「列设置」勾选要显示的列 · 支持批量新增与按条件批量删除 · 可用「排序」下拉或点表头切换排序 · 图表在「数据看板 / 趋势分析」标签，与明细分离 · 每 5 秒自动同步</div>\n", fp);
    fputs("<div id=\"tableWrap\" class=\"table-wrap\"><table><thead><tr>\n", fp);
    fputs("<th data-key=\"id\">学号</th><th data-key=\"name\">姓名</th><th data-key=\"school_year\">学年</th>\n", fp);
    fputs("<th data-key=\"major\">专业</th><th data-key=\"classno\">班级</th><th data-key=\"gender\">性别</th>\n", fp);
    fputs("<th data-key=\"math\">数学</th><th data-key=\"c_lang\">C语言</th><th data-key=\"english\">英语</th>\n", fp);
    fputs("<th data-key=\"total\">总分</th><th data-key=\"avg\">均分</th><th data-key=\"date\">日期</th><th>操作</th>\n", fp);
    fputs("</tr></thead><tbody id=\"tbody\"></tbody></table></div>\n", fp);
    fputs("<div class=\"table-foot\"><button id=\"btnMore\" class=\"ghost toggle\" hidden>展开全部 ↓</button>"
          "<div id=\"pager\" class=\"pager\" hidden></div></div>\n</section>\n</div>\n", fp);

    /* 标签页三：趋势分析（各学年平均分柱状图，图表与数据分离） */
    fputs("<div class=\"tabpage\" id=\"page-trend\" hidden>\n", fp);
    fputs("<section class=\"panel\"><h2>各学年三科成绩趋势</h2>\n", fp);
    fputs("<p class=\"hint\">每个学年一组，从左到右为数学 / C语言 / 英语平均分；柱顶为分数，下方为该学年均分、记录数与及格率（随筛选联动）。</p>\n", fp);
    fputs("<div class=\"glegend\"><span><b style=\"background:#0ea5e9\"></b>数学</span>"
          "<span><b style=\"background:#8b5cf6\"></b>C语言</span>"
          "<span><b style=\"background:#10b981\"></b>英语</span></div>\n", fp);
    fputs("<div class=\"trend3\" id=\"trend\"></div></section>\n", fp);
    fputs("<section class=\"panel\"><h2>各学年分数段结构</h2>\n", fp);
    fputs("<p class=\"hint\">每个学年按均分拆成五档，横条按人数比例堆叠，可看出每年成绩结构的迁移。</p>\n", fp);
    fputs("<div id=\"yearStack\" class=\"bars\"></div>\n", fp);
    fputs("<div class=\"seglegend\"><span><b style=\"background:#fb7185\"></b>&lt;60</span>"
          "<span><b style=\"background:#fbbf24\"></b>60-69</span><span><b style=\"background:#facc15\"></b>70-79</span>"
          "<span><b style=\"background:#34d399\"></b>80-89</span><span><b style=\"background:#60a5fa\"></b>90+</span></div></section>\n", fp);
    fputs("<section class=\"panel\"><h2>各专业平均分排名</h2>\n", fp);
    fputs("<p class=\"hint\">按专业汇总均分并从高到低排列，条形长度按最高专业等比缩放。</p>\n", fp);
    fputs("<div id=\"majorRank\" class=\"bars\"></div></section>\n", fp);
    fputs("</div>\n", fp);
    fputs("</main>\n", fp);

    fputs("<div class=\"modal\" id=\"formModal\" hidden><div class=\"modal-card\"><h2 id=\"formTitle\">新增学生</h2><div class=\"form-grid\">\n", fp);
    fputs("<label>学号<input id=\"f_id\" maxlength=\"15\"></label>\n", fp);
    fputs("<label>姓名<input id=\"f_name\" maxlength=\"31\"></label>\n", fp);
    fputs("<label>学年<select id=\"f_year\"><option>2023-2024</option><option>2024-2025</option><option>2025-2026</option></select></label>\n", fp);
    fputs("<label>性别<input id=\"f_gender\" maxlength=\"7\" value=\"男\"></label>\n", fp);
    fputs("<label>年龄<input id=\"f_age\" type=\"number\" value=\"20\"></label>\n", fp);
    fputs("<label>专业<input id=\"f_major\" maxlength=\"31\"></label>\n", fp);
    fputs("<label>班级<input id=\"f_classno\" maxlength=\"15\"></label>\n", fp);
    fputs("<label>记录日期<input id=\"f_date\" type=\"date\"></label>\n", fp);
    fputs("<label>数学<input id=\"f_math\" type=\"number\" value=\"0\"></label>\n", fp);
    fputs("<label>C语言<input id=\"f_c\" type=\"number\" value=\"0\"></label>\n", fp);
    fputs("<label>英语<input id=\"f_eng\" type=\"number\" value=\"0\"></label>\n", fp);
    fputs("</div><div class=\"form-actions\"><button id=\"btnCancel\" class=\"ghost\">取消</button>"
          "<button id=\"btnSave\" class=\"primary\">保存</button></div></div></div>\n", fp);

    fputs("<div class=\"modal\" id=\"detailModal\" hidden><div class=\"modal-card\"><h2>学生详情</h2>\n", fp);
    fputs("<div id=\"detailBody\"></div><div class=\"form-actions\"><button id=\"btnClose\" class=\"ghost\">关闭</button></div>"
          "</div></div>\n", fp);

    /* ---------- 批量新增弹窗 ---------- */
    fputs("<div class=\"modal\" id=\"batchAddModal\" hidden><div class=\"modal-card\"><h2>批量新增学生</h2>\n", fp);
    fputs("<p class=\"batch-note\">每行一名学生，字段用英文逗号分隔，顺序：<code>学号,姓名,性别,年龄,专业,班级,学年,数学,C语言,英语,日期</code>"
          "。学号重复的行会自动跳过，成绩需在 0-100。第一行若为表头会自动忽略。</p>\n", fp);
    fputs("<textarea id=\"batchText\" placeholder=\"20230001-24,张伟,男,20,计算机科学与技术,计科2301,2023-2024,85,78,90,2024-06-10\"></textarea>\n", fp);
    fputs("<div class=\"form-actions\"><span id=\"batchAddInfo\" class=\"hint\"></span>"
          "<button id=\"btnBatchAddCancel\" class=\"ghost\">取消</button>"
          "<button id=\"btnBatchAddDo\" class=\"primary\">确认新增</button></div></div></div>\n", fp);

    /* ---------- 批量删除弹窗 ---------- */
    fputs("<div class=\"modal\" id=\"batchDelModal\" hidden><div class=\"modal-card\"><h2>批量删除学生</h2>\n", fp);
    fputs("<p class=\"batch-note\">按条件筛选后一次性删除所有匹配记录，操作会影响所有访问者，请先确认范围。</p>\n", fp);
    fputs("<div class=\"batch-cond\"><select id=\"bdField\">"
          "<option value=\"school_year\">按学年</option><option value=\"classno\">按班级</option><option value=\"id\">按学号前缀</option></select>"
          "<input id=\"bdValue\" placeholder=\"输入匹配值\"><button id=\"bdPreview\" class=\"ghost\">预览匹配</button></div>\n", fp);
    fputs("<div id=\"bdInfo\" class=\"hint\"></div>\n", fp);
    fputs("<div class=\"form-actions\"><button id=\"btnBatchDelCancel\" class=\"ghost\">取消</button>"
          "<button id=\"btnBatchDelDo\" class=\"danger\">确认删除</button></div></div></div>\n", fp);

    /* ---------- 列设置弹窗 ---------- */
    fputs("<div class=\"modal\" id=\"colsModal\" hidden><div class=\"modal-card\"><h2>列设置</h2>\n", fp);
    fputs("<p class=\"batch-note\">勾选需要在表格中显示的列。「操作」列始终保留，至少保留一列。</p>\n", fp);
    fputs("<div class=\"cols-grid\" id=\"colsGrid\"></div>\n", fp);
    fputs("<div class=\"form-actions\"><button id=\"btnColsReset\" class=\"ghost\">恢复默认</button>"
          "<button id=\"btnColsClose\" class=\"primary\">完成</button></div></div></div>\n", fp);

    /* ---------- C 把当前学生数据内嵌为 JSON（仅作离线兜底展示） ---------- */
    fputs("<script src=\"https://cdn.jsdelivr.net/npm/@tencent-ai/workbuddy-cloud-sdk@dev/lib/index.global.js\"></script>\n", fp);
    fputs("<script>\nconst INITIAL=[\n", fp);
    for (i = 0; i < n; i++) {
        fputs("{\"id\":\"", fp);    json_str(sorted[i].id, fp);
        fputs("\",\"name\":\"", fp); json_str(sorted[i].name, fp);
        fputs("\",\"gender\":\"", fp); json_str(sorted[i].gender, fp);
        fprintf(fp, "\",\"age\":%d,\"major\":\"", sorted[i].age);
        json_str(sorted[i].major, fp);
        fputs("\",\"classno\":\"", fp); json_str(sorted[i].classno, fp);
        fputs("\",\"school_year\":\"", fp); json_str(sorted[i].school_year, fp);
        fprintf(fp, "\",\"math\":%.1f,\"c_lang\":%.1f,\"english\":%.1f,\"total\":%.1f,\"avg\":%.1f,\"date\":\"",
                sorted[i].math, sorted[i].c_lang, sorted[i].english,
                sorted[i].total, sorted[i].avg);
        json_str(sorted[i].date, fp);
        fputs("\"}", fp);
        fputs(i == n - 1 ? "\n" : ",\n", fp);
    }
    fputs("];\n", fp);

    /* ---------- 原生 JS：云数据库为唯一数据源 ---------- */
    fputs("const PUBLIC_CONFIG={endpoint:\"https://student-grade-manager-57470.app.workbuddy.host\","
          "oauthRelayBaseUrl:\"https://www.workbuddy.cn/v2/as/genie-baas/oauth\","
          "publishableKey:\"wbpk_zG898SYuMCbJYUp9qS28f9_3JCo26vBCEPvAN1T4MIrF3i8F4bf5dtk\"};\n", fp);
    fputs("const TABLE='student_scores';\n", fp);
    fprintf(fp, "const BUILD_ID=\"%s %s\";\n", __DATE__, __TIME__);
    fputs("let cloud=null,cloudReady=false,writing=0;\n", fp);
    fputs("let rows=INITIAL.map(r=>({...r}));\n", fp);
    fputs("let sortKey='total',sortDir=-1,query='',year='all',band='all',editingId=null,dateFrom='',dateTo='';\n", fp);
    fputs("let expanded=false,page=1,PREVIEW=12,PAGE_SIZE=20;\n", fp);
    fputs("const COLS=[['id','学号'],['name','姓名'],['school_year','学年'],['major','专业'],['classno','班级'],"
          "['gender','性别'],['math','数学'],['c_lang','C语言'],['english','英语'],['total','总分'],['avg','均分'],['date','日期']];\n", fp);
    fputs("const COL_DEFAULT=['id','name','school_year','major','classno','gender','math','c_lang','english','total','avg','date'];\n", fp);
    fputs("let visCols=COL_DEFAULT.slice();\n", fp);
    fputs("function setSync(msg,err){const el=document.getElementById('syncState');el.textContent=msg;el.className=err?'sync err':'sync';}\n", fp);
    fputs("function shortErr(e){const m=(e&&(e.message||e.hint||e.error_description))||String(e||'未知错误');return m.length>80?m.slice(0,80)+'…':m;}\n", fp);
    fputs("function iso(d){return d.getFullYear()+'-'+String(d.getMonth()+1).padStart(2,'0')+'-'+String(d.getDate()).padStart(2,'0');}\n", fp);
    fputs("function todayISO(){return iso(new Date());}\n", fp);
    fputs("function calc(r){r.total=+(r.math+r.c_lang+r.english).toFixed(1);r.avg=+(r.total/3).toFixed(1);return r;}\n", fp);
    fputs("function esc(s){return String(s==null?'':s).replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/>/g,'&gt;');}\n", fp);
    fputs("function key(s){return encodeURIComponent(String(s)).replace(/'/g,'%27');}\n", fp);
    fputs("function applyPeriod(p){const t=new Date();let from='',to='';\n", fp);
    fputs(" document.getElementById('dateRange').hidden=(p!=='custom');\n", fp);
    fputs(" if(p==='month'){from=t.getFullYear()+'-'+String(t.getMonth()+1).padStart(2,'0')+'-01';to=todayISO();}\n", fp);
    fputs(" else if(p==='m1'){const d=new Date(t);d.setMonth(d.getMonth()-1);from=iso(d);to=todayISO();}\n", fp);
    fputs(" else if(p==='m3'){const d=new Date(t);d.setMonth(d.getMonth()-3);from=iso(d);to=todayISO();}\n", fp);
    fputs(" dateFrom=from;dateTo=to;document.getElementById('dateFrom').value=from;document.getElementById('dateTo').value=to;\n", fp);
    fputs(" document.getElementById('period').value=p;onFilter();}\n", fp);
    fputs("function filtered(){const q=query.trim().toLowerCase();\n", fp);
    fputs(" let out=rows.filter(r=>{const d=r.date||'';\n", fp);
    fputs("  if(year!=='all'&&r.school_year!==year)return false;\n", fp);
    fputs("  if(dateFrom&&(!d||d<dateFrom))return false;if(dateTo&&(!d||d>dateTo))return false;\n", fp);
    fputs("  const hay=(r.id+' '+r.name+' '+r.gender+' '+r.major+' '+r.classno+' '+(r.school_year||'')+' '+d).toLowerCase();\n", fp);
    fputs("  if(q&&hay.indexOf(q)<0)return false;if(band==='all')return true;const a=r.avg;\n", fp);
    fputs("  if(band==='lt60')return a<60;if(band==='b60')return a>=60&&a<70;if(band==='b70')return a>=70&&a<80;\n", fp);
    fputs("  if(band==='b80')return a>=80&&a<90;if(band==='b90')return a>=90;return true;});\n", fp);
    fputs(" out.sort((x,y)=>{const a=x[sortKey],b=y[sortKey];\n", fp);
    fputs("  if(typeof a==='string')return sortDir*a.localeCompare(b,'zh');return sortDir*(a-b);});return out;}\n", fp);
    fputs("function pill(a){const c=a<60?'bad':a<70?'warn':'ok';return '<span class=badge '+c+'>'+(a<60?'待提高':a<70?'及格':'良好')+'</span>';}\n", fp);
    fputs("function onFilter(){page=1;render();}\n", fp);
    fputs("function resetFilter(){query='';document.getElementById('q').value='';\n", fp);
    fputs(" document.getElementById('year').value='all';year='all';\n", fp);
    fputs(" document.getElementById('band').value='all';band='all';\n", fp);
    fputs(" document.getElementById('sortKey').value='total';document.getElementById('sortDir').value='desc';\n", fp);
    fputs(" sortKey='total';sortDir=-1;\n", fp);
    fputs(" document.getElementById('period').value='all';dateFrom='';dateTo='';\n", fp);
    fputs(" document.getElementById('dateRange').hidden=true;\n", fp);
    fputs(" document.getElementById('dateFrom').value='';document.getElementById('dateTo').value='';\n", fp);
    fputs(" expanded=false;page=1;document.getElementById('tableWrap').classList.remove('expanded');\n", fp);
    fputs(" document.getElementById('btnToggle').textContent='展开全部 ↓';render();}\n", fp);
    fputs("function toggleRows(v){expanded=typeof v==='boolean'?v:!expanded;if(expanded)page=1;\n", fp);
    fputs(" document.getElementById('tableWrap').classList.toggle('expanded',expanded);\n", fp);
    fputs(" document.getElementById('btnToggle').textContent=expanded?'收起列表 ↑':'展开全部 ↓';render();}\n", fp);
    fputs("function render(){const list=filtered(),cnt=list.length;\n", fp);
    fputs(" const pages=Math.max(1,Math.ceil(cnt/PAGE_SIZE));if(page>pages)page=pages;if(page<1)page=1;\n", fp);
    fputs(" const shown=expanded?list.slice((page-1)*PAGE_SIZE,page*PAGE_SIZE):list.slice(0,PREVIEW);\n", fp);
    fputs(" document.getElementById('sortKey').value=sortKey;document.getElementById('sortDir').value=sortDir===1?'asc':'desc';\n", fp);
    fputs(" const avg=cnt?list.reduce((s,r)=>s+r.avg,0)/cnt:0;\n", fp);
    fputs(" const mx=cnt?Math.max(...list.map(r=>r.total)):0;\n", fp);
    fputs(" const pass=cnt?list.filter(r=>r.avg>=60).length:0;\n", fp);
    fputs(" document.getElementById('statN').textContent=cnt;\n", fp);
    fputs(" document.getElementById('statAvg').textContent=avg.toFixed(1);\n", fp);
    fputs(" document.getElementById('statMax').textContent=mx.toFixed(1);\n", fp);
    fputs(" document.getElementById('statPass').textContent=(cnt?pass*100/cnt:0).toFixed(1)+'%';\n", fp);
    fputs(" const totals=list.map(r=>r.total).sort((a,b)=>a-b);\n", fp);
    fputs(" const mn=cnt?totals[0]:0;\n", fp);
    fputs(" const med=cnt?(totals[Math.floor((cnt-1)/2)]+totals[Math.floor(cnt/2)])/2:0;\n", fp);
    fputs(" const exc=cnt?list.filter(r=>r.avg>=90).length*100/cnt:0;\n", fp);
    fputs(" const male=list.filter(r=>r.gender==='男').length,female=cnt-male;\n", fp);
    fputs(" document.getElementById('statMin').textContent=mn.toFixed(1);\n", fp);
    fputs(" document.getElementById('statMed').textContent=med.toFixed(1);\n", fp);
    fputs(" document.getElementById('statExc').textContent=exc.toFixed(1)+'%';\n", fp);
    fputs(" document.getElementById('statGender').innerHTML='<span style=\"color:#2563eb\">'+male+'</span> / <span style=\"color:#db2777\">'+female+'</span>';\n", fp);
    fputs(" const subj=[['数学','math','#0ea5e9'],['C语言','c_lang','#8b5cf6'],['英语','english','#10b981']];\n", fp);
    fputs(" const smax=Math.max(1,...subj.map(s=>cnt?list.reduce((t,r)=>t+(+r[s[1]]||0),0)/cnt:0));\n", fp);
    fputs(" document.getElementById('subjectBoxes').innerHTML=subj.map(s=>{const v=cnt?list.reduce((t,r)=>t+(+r[s[1]]||0),0)/cnt:0;\n", fp);
    fputs("  return '<div class=stat-box><div class=v style=\"color:'+s[2]+'\">'+v.toFixed(1)+'</div>'+\n", fp);
    fputs("  '<div class=l>'+s[0]+'平均分</div><div class=sub>占全科比 '+(cnt?(v*3/(list.reduce((t,r)=>t+r.total,0)||1)*100).toFixed(1):0)+'%</div></div>';}).join('');\n", fp);
    fputs(" const mp=cnt?male*100/cnt:0;\n", fp);
    fputs(" document.getElementById('genderBar').innerHTML='<span style=\"width:'+mp+'%;background:linear-gradient(90deg,#38bdf8,#2563eb)\">'+"
          "(mp>=12?male+' 人 '+mp.toFixed(1)+'%':'')+'</span>'+\n", fp);
    fputs("  '<span style=\"width:'+(100-mp)+'%;background:linear-gradient(90deg,#f472b6,#db2777)\">'+"
          "((100-mp)>=12?female+' 人 '+(100-mp).toFixed(1)+'%':'')+'</span>';\n", fp);
    fputs(" document.getElementById('genderLegend').innerHTML='<span><b style=\"background:#2563eb\"></b>男生 '+male+' 人 · '+mp.toFixed(1)+'%</span>'+\n", fp);
    fputs("  '<span><b style=\"background:#db2777\"></b>女生 '+female+' 人 · '+(100-mp).toFixed(1)+'%</span>';\n", fp);
    fputs(" document.getElementById('cntHint').textContent='当前显示 '+cnt+' / '+rows.length+' 条记录';\n", fp);
    fputs(" const tb=document.getElementById('tbody'),N=visCols.length;\n", fp);
    fputs(" document.querySelector('#tableWrap thead tr').innerHTML=visCols.map(k=>{\n", fp);
    fputs("  const lab=COLS.find(c=>c[0]===k)[1];return '<th data-key='+k+'>'+lab+'</th>';}).join('')+'<th>操作</th>';\n", fp);
    fputs(" bindTh();\n", fp);
    fputs(" const cell=(r,k)=>{if(k==='name')return '<b>'+esc(r.name)+'</b>';\n", fp);
    fputs("  if(k==='school_year')return '<span class=year-tag>'+esc(r.school_year||'')+'</span>';\n", fp);
    fputs("  if(k==='total')return '<b>'+r.total.toFixed(1)+'</b>';\n", fp);
    fputs("  if(k==='avg')return pill(r.avg)+' '+r.avg.toFixed(1);\n", fp);
    fputs("  if(k==='math'||k==='c_lang'||k==='english')return (+r[k]).toFixed(0);\n", fp);
    fputs("  return esc(r[k]==null?'':r[k]);};\n", fp);
    fputs(" if(!cnt){tb.innerHTML='<tr><td colspan='+(N+1)+' class=empty>没有匹配的数据，试试放宽筛选条件</td></tr>';}\n", fp);
    fputs(" else{tb.innerHTML=shown.map(r=>'<tr>'+visCols.map(k=>'<td>'+cell(r,k)+'</td>').join('')+\n", fp);
    fputs("  '<td><button class=\"mini ghost\" data-view='+key(r.id)+'>详情</button>'+\n", fp);
    fputs("  '<button class=\"mini ghost\" data-edit='+key(r.id)+'>编辑</button>'+\n", fp);
    fputs("  '<button class=\"mini danger\" data-del='+key(r.id)+'>删除</button></td></tr>').join('');}\n", fp);
    fputs(" const more=document.getElementById('btnMore'),pager=document.getElementById('pager');\n", fp);
    fputs(" more.hidden=expanded||cnt<=PREVIEW;pager.hidden=!expanded;\n", fp);
    fputs(" if(!more.hidden)more.textContent='展开全部 '+cnt+' 条 ↓';\n", fp);
    fputs(" if(expanded){\n", fp);
    fputs("  let from=Math.max(1,page-2),to=Math.min(pages,from+4);from=Math.max(1,to-4);\n", fp);
    fputs("  let h='<span class=page-info>第 '+page+' / '+pages+' 页 · 共 '+cnt+' 条</span>';\n", fp);
    fputs("  h+='<button class=\"ghost\" data-pg=\"1\">首页</button>';\n", fp);
    fputs("  h+='<button class=\"ghost\" data-pg=\"'+Math.max(1,page-1)+'\"'+(page===1?' disabled':'')+'>上一页</button>';\n", fp);
    fputs("  for(let p=from;p<=to;p++)h+='<button class=\"'+(p===page?'cur ghost':'ghost')+'\" data-pg=\"'+p+'\">'+p+'</button>';\n", fp);
    fputs("  h+='<button class=\"ghost\" data-pg=\"'+Math.min(pages,page+1)+'\"'+(page===pages?' disabled':'')+'>下一页</button>';\n", fp);
    fputs("  h+='<button class=\"ghost\" data-pg=\"'+pages+'\">末页</button>';\n", fp);
    fputs("  pager.innerHTML=h;}\n", fp);
    fputs(" const seg=[0,0,0,0,0];list.forEach(r=>{const a=r.avg;seg[a<60?0:a<70?1:a<80?2:a<90?3:4]++;});\n", fp);
    fputs(" const top=Math.max(1,...seg),labels=['<60','60-69','70-79','80-89','90+'];\n", fp);
    fputs(" const colors=[['#fb7185','#e11d48'],['#fbbf24','#d97706'],['#facc15','#ca8a04'],"
          "['#34d399','#059669'],['#60a5fa','#2563eb']];\n", fp);
    fputs(" document.getElementById('bars').innerHTML=seg.map((v,i)=>{const w=v?(v*100/top).toFixed(1):0;\n", fp);
    fputs("  return '<div class=bar-row><span class=bar-label>'+labels[i]+'</span>'+\n", fp);
    fputs("  '<span class=bar-track><span class=bar-fill style='+JSON.stringify('width:'+w+'%;background:linear-gradient(90deg,'+colors[i][0]+','+colors[i][1]+')')+'></span></span>'+\n", fp);
    fputs("  '<span class=bar-count>'+v+' 人 · '+(cnt?(v*100/cnt).toFixed(0):0)+'%</span></div>';}).join('');\n", fp);
    fputs(" renderTrend(list);}\n", fp);
    fputs("function renderTrend(list){\n", fp);
    fputs(" const ys=['2023-2024','2024-2025','2025-2026'];\n", fp);
    fputs(" const subj=[['数学','math','#0ea5e9'],['C语言','c_lang','#8b5cf6'],['英语','english','#10b981']];\n", fp);
    fputs(" const g=ys.map(y=>{const sub=list.filter(r=>r.school_year===y),n=sub.length;\n", fp);
    fputs("  const m=k=>n?sub.reduce((t,r)=>t+(+r[k]||0),0)/n:0;\n", fp);
    fputs("  return {y:y,n:n,avg:n?sub.reduce((s,r)=>s+r.avg,0)/n:0,\n", fp);
    fputs("   pass:n?sub.filter(r=>r.avg>=60).length*100/n:0,sc:subj.map(s=>m(s[1])),sub:sub};});\n", fp);
    fputs(" const mx=Math.max(1,...g.flatMap(x=>x.sc));\n", fp);
    fputs(" document.getElementById('trend').innerHTML=g.map(x=>{\n", fp);
    fputs("  const bars=x.sc.map((v,i)=>{const h=v?Math.max(3,v/mx*118):3,c=subj[i][2];\n", fp);
    fputs("   return '<div class=tg-bar style=\"height:'+h.toFixed(0)+'px;background:linear-gradient(180deg,'+c+','+c+')\"><i>'+v.toFixed(0)+'</i></div>';}).join('');\n", fp);
    fputs("  return '<div class=tg-col><div class=tg-cap>'+x.avg.toFixed(1)+'</div><div class=tg-group>'+bars+'</div>'+\n", fp);
    fputs("   '<div class=tg-cap>'+x.y+'</div><div class=tg-sub>'+x.n+' 条 · 及格 '+x.pass.toFixed(0)+'%</div></div>';}).join('');\n", fp);
    fputs(" const segs=[['<60','#fb7185'],['60-69','#fbbf24'],['70-79','#facc15'],['80-89','#34d399'],['90+','#60a5fa']];\n", fp);
    fputs(" document.getElementById('yearStack').innerHTML=g.map(x=>{const n=x.sub.length||1;\n", fp);
    fputs("  const s=[0,0,0,0,0];x.sub.forEach(r=>{const a=r.avg;s[a<60?0:a<70?1:a<80?2:a<90?3:4]++;});\n", fp);
    fputs("  return '<div class=bar-row><span class=bar-label>'+x.y+'</span><span class=stack>'+\n", fp);
    fputs("   s.map((v,i)=>'<i style=\"width:'+(v*100/n).toFixed(1)+'%;background:'+segs[i][1]+'\" title=\"'+segs[i][0]+'：'+v+' 人\"></i>').join('')+\n", fp);
    fputs("   '</span><span class=bar-count>'+x.sub.length+' 条</span></div>';}).join('');\n", fp);
    fputs(" const mmap={};list.forEach(r=>{const m=r.major||'未填';if(!mmap[m])mmap[m]={n:0,s:0};mmap[m].n++;mmap[m].s+=r.avg;});\n", fp);
    fputs(" const majors=Object.keys(mmap).map(m=>({m:m,n:mmap[m].n,a:mmap[m].s/mmap[m].n})).sort((p,q)=>q.a-p.a);\n", fp);
    fputs(" const amax=Math.max(1,...majors.map(x=>x.a));\n", fp);
    fputs(" document.getElementById('majorRank').innerHTML=majors.map(x=>{const w=(x.a/amax*100).toFixed(1);\n", fp);
    fputs("  return '<div class=bar-row><span class=bar-label>'+esc(x.m)+'</span>'+\n", fp);
    fputs("   '<span class=bar-track><span class=bar-fill style=\"width:'+w+'%;background:linear-gradient(90deg,#818cf8,#4f46e5)\"></span></span>'+\n", fp);
    fputs("   '<span class=bar-count>'+x.a.toFixed(1)+' 分 · '+x.n+' 人</span></div>';}).join('');}\n", fp);

    fputs("async function loadCloud(silent){\n", fp);
    fputs(" if(!silent)setSync('正在从云端读取…',false);\n", fp);
    fputs(" try{\n", fp);
    fputs("  const {data,error}=await cloud.database.from(TABLE)\n", fp);
    fputs("   .select('id,name,gender,age,major,classno,school_year,math,c_lang,english,total,avg,date').order('date',{ascending:false});\n", fp);
    fputs("  if(error)throw error;\n", fp);
    fputs("  rows=(data||[]).map(r=>calc({id:r.id,name:r.name,gender:r.gender||'',age:+r.age||20,\n", fp);
    fputs("   major:r.major||'',classno:r.classno||'',school_year:r.school_year||'',math:+r.math,c_lang:+r.c_lang,english:+r.english,date:r.date||''}));\n", fp);
    fputs("  cloudReady=true;setSync('云端已同步 · '+rows.length+' 条',false);render();\n", fp);
    fputs(" }catch(e){cloudReady=false;setSync('云端连接失败：'+shortErr(e),true);render();}\n", fp);
    fputs("}\n", fp);
    fputs("async function cloudUpsert(rec){\n", fp);
    fputs(" const payload={id:rec.id,name:rec.name,gender:rec.gender,age:rec.age,major:rec.major,classno:rec.classno,school_year:rec.school_year,\n", fp);
    fputs("  math:rec.math,c_lang:rec.c_lang,english:rec.english,total:rec.total,avg:rec.avg,date:rec.date};\n", fp);
    fputs(" const {data,error}=await cloud.database.from(TABLE).upsert(payload).select();\n", fp);
    fputs(" if(error)throw error;if(!data||!data.length)throw new Error('服务端未确认写入');\n", fp);
    fputs("}\n", fp);
    fputs("async function cloudDelete(id){\n", fp);
    fputs(" const {data,error}=await cloud.database.from(TABLE).delete().eq('id',id).select();\n", fp);
    fputs(" if(error)throw error;if(!data||!data.length)throw new Error('未找到该记录或无权删除');\n", fp);
    fputs("}\n", fp);
    fputs("async function withWrite(fn){\n", fp);
    fputs(" if(!cloudReady||!cloud){alert('云端尚未连接成功，改动暂不能保存');return false;}\n", fp);
    fputs(" writing++;setSync('正在写入云端…',false);\n", fp);
    fputs(" try{await fn();await loadCloud(true);return true;}\n", fp);
    fputs(" catch(e){setSync('写入失败：'+shortErr(e),true);alert('保存失败：'+shortErr(e));return false;}\n", fp);
    fputs(" finally{writing--;}\n", fp);
    fputs("}\n", fp);

    /* 批量新增：解析 textarea 的 CSV 行，去重后一次写入 */
    fputs("function parseBatch(text){\n", fp);
    fputs(" const lines=text.split(/\\r?\\n/).map(s=>s.trim()).filter(s=>s.length);let ok=[],bad=[],dup=0;\n", fp);
    fputs(" lines.forEach((ln,i)=>{\n", fp);
    fputs("  const f=ln.split(',');if(i===0&&f[0].trim()==='id')return;\n", fp);
    fputs("  if(f.length<11){bad.push('第'+(i+1)+'行字段不足');return;}\n", fp);
    fputs("  const id=f[0].trim(),name=f[1].trim(),sy=f[6].trim();\n", fp);
    fputs("  if(!id||!name||!sy){bad.push('第'+(i+1)+'行学号/姓名/学年为空');return;}\n", fp);
    fputs("  if(id.indexOf(',')>=0||rows.some(r=>r.id===id)){dup++;return;}\n", fp);
    fputs("  const m=+f[7],c=+f[8],e2=+f[9];\n", fp);
    fputs("  if(!(m>=0&&m<=100&&c>=0&&c<=100&&e2>=0&&e2<=100)){bad.push('第'+(i+1)+'行成绩越界');return;}\n", fp);
    fputs("  const dt=/^\\d{4}-\\d{2}-\\d{2}$/.test(f[10].trim())?f[10].trim():todayISO();\n", fp);
    fputs("  ok.push(calc({id:id,name:name,gender:f[2].trim()||'男',age:+f[3]||20,major:f[4].trim(),\n", fp);
    fputs("   classno:f[5].trim(),school_year:sy,math:m,c_lang:c,english:e2,date:dt}));});\n", fp);
    fputs(" return {ok:ok,bad:bad,dup:dup};}\n", fp);
    fputs("function batchDelMatches(){\n", fp);
    fputs(" const field=document.getElementById('bdField').value,val=document.getElementById('bdValue').value.trim();\n", fp);
    fputs(" if(!val)return [];const prefix=(field==='id');\n", fp);
    fputs(" return rows.filter(r=>{const v=String(r[field]||'');return prefix?v.indexOf(val)===0:v===val;});}\n", fp);
    fputs("document.getElementById('btnBatchAdd').onclick=()=>{\n", fp);
    fputs(" document.getElementById('batchText').value='';document.getElementById('batchAddInfo').textContent='';\n", fp);
    fputs(" document.getElementById('batchAddModal').hidden=false;};\n", fp);
    fputs("document.getElementById('batchText').addEventListener('input',e=>{\n", fp);
    fputs(" const p=parseBatch(e.target.value);document.getElementById('batchAddInfo').textContent=\n", fp);
    fputs("  '可新增 '+p.ok.length+' 条'+(p.dup?' · 重复 '+p.dup+' 条':'')+(p.bad.length?' · 错误 '+p.bad.length+' 条':'');});\n", fp);
    fputs("document.getElementById('btnBatchAddCancel').onclick=()=>{document.getElementById('batchAddModal').hidden=true;};\n", fp);
    fputs("document.getElementById('btnBatchAddDo').onclick=async()=>{\n", fp);
    fputs(" const p=parseBatch(document.getElementById('batchText').value);\n", fp);
    fputs(" if(!p.ok.length){alert('没有可新增的有效记录'+(p.bad.length?'：'+p.bad.slice(0,3).join('；'):''));return;}\n", fp);
    fputs(" const msg='确认新增 '+p.ok.length+' 条记录？所有访问者都会看到。'+(p.bad.length?'\\n另有 '+p.bad.length+' 行格式错误将被忽略。':'');\n", fp);
    fputs(" if(!confirm(msg))return;\n", fp);
    fputs(" const ok=await withWrite(async()=>{for(const r of p.ok)await cloudUpsert(r);});\n", fp);
    fputs(" if(ok){document.getElementById('batchAddModal').hidden=true;alert('成功新增 '+p.ok.length+' 条。');}};\n", fp);
    fputs("document.getElementById('btnBatchDel').onclick=()=>{\n", fp);
    fputs(" document.getElementById('bdValue').value='';document.getElementById('bdInfo').textContent='';\n", fp);
    fputs(" document.getElementById('batchDelModal').hidden=false;};\n", fp);
    fputs("document.getElementById('bdPreview').onclick=()=>{\n", fp);
    fputs(" const list=batchDelMatches(),val=document.getElementById('bdValue').value.trim();\n", fp);
    fputs(" if(!val){document.getElementById('bdInfo').textContent='请先输入匹配值';return;}\n", fp);
    fputs(" document.getElementById('bdInfo').textContent='匹配 '+list.length+' 条'+(list.length?'：'+list.slice(0,5).map(r=>r.name+'('+r.id+')').join('、'):'');};\n", fp);
    fputs("document.getElementById('btnBatchDelCancel').onclick=()=>{document.getElementById('batchDelModal').hidden=true;};\n", fp);
    fputs("document.getElementById('btnBatchDelDo').onclick=async()=>{\n", fp);
    fputs(" const list=batchDelMatches();if(!list.length){alert('没有匹配的记录，未做改动');return;}\n", fp);
    fputs(" if(!confirm('将删除 '+list.length+' 条匹配记录，所有访问者都会看到改动。确认删除？'))return;\n", fp);
    fputs(" const ok=await withWrite(async()=>{for(const r of list)await cloudDelete(r.id);});\n", fp);
    fputs(" if(ok){document.getElementById('batchDelModal').hidden=true;alert('成功删除 '+list.length+' 条。');}};\n", fp);

    fputs("document.getElementById('q').addEventListener('input',e=>{query=e.target.value;onFilter();});\n", fp);
    fputs("document.getElementById('year').addEventListener('change',e=>{year=e.target.value;onFilter();});\n", fp);
    fputs("document.getElementById('band').addEventListener('change',e=>{band=e.target.value;onFilter();});\n", fp);
    fputs("document.getElementById('sortKey').addEventListener('change',e=>{sortKey=e.target.value;"
          "sortDir=['id','name','major','classno','gender','date','school_year'].indexOf(sortKey)>=0?1:-1;onFilter();});\n", fp);
    fputs("document.getElementById('sortDir').addEventListener('change',e=>{sortDir=e.target.value==='asc'?1:-1;onFilter();});\n", fp);
    fputs("document.getElementById('period').addEventListener('change',e=>{applyPeriod(e.target.value);});\n", fp);
    fputs("document.getElementById('dateFrom').addEventListener('change',e=>{dateFrom=e.target.value;document.getElementById('period').value='custom';document.getElementById('dateRange').hidden=false;onFilter();});\n", fp);
    fputs("document.getElementById('dateTo').addEventListener('change',e=>{dateTo=e.target.value;document.getElementById('period').value='custom';document.getElementById('dateRange').hidden=false;onFilter();});\n", fp);
    fputs("document.getElementById('btnRefresh').onclick=()=>loadCloud(false);\n", fp);
    fputs("document.getElementById('btnResetFilter').onclick=resetFilter;\n", fp);
    fputs("document.getElementById('btnToggle').onclick=()=>toggleRows();\n", fp);
    fputs("document.getElementById('tableTitle').onclick=()=>toggleRows();\n", fp);
    fputs("document.getElementById('btnMore').onclick=()=>toggleRows();\n", fp);
    fputs("document.getElementById('pager').addEventListener('click',e=>{const p=e.target.getAttribute('data-pg');if(p){page=+p;render();}});\n", fp);
    fputs("function bindTh(){document.querySelectorAll('#tableWrap th[data-key]').forEach(th=>th.onclick=()=>{\n", fp);
    fputs(" const k=th.getAttribute('data-key');\n", fp);
    fputs(" if(sortKey===k)sortDir=-sortDir;else{sortKey=k;sortDir=(k==='id'||k==='name'||k==='major'||k==='classno'||k==='gender'||k==='date'||k==='school_year')?1:-1;}\n", fp);
    fputs(" onFilter();});}\n", fp);
    fputs("document.getElementById('tbody').addEventListener('click',async e=>{\n", fp);
    fputs(" const v0=e.target.getAttribute('data-view');const v=v0?decodeURIComponent(v0):null;\n", fp);
    fputs(" if(v){const r=rows.find(x=>x.id===v);if(r){document.getElementById('detailBody').innerHTML=\n", fp);
    fputs("  '<div class=detail-line><b>'+esc(r.id)+'　'+esc(r.name)+'</b></div>'+\n", fp);
    fputs("  '<div class=detail-line>学年 '+esc(r.school_year||'')+' · 性别 '+esc(r.gender)+' · 年龄 '+r.age+'</div>'+\n", fp);
    fputs("  '<div class=detail-line>专业 '+esc(r.major)+' · 班级 '+esc(r.classno)+'</div>'+\n", fp);
    fputs("  '<div class=detail-line>数学 '+r.math.toFixed(1)+' / C语言 '+r.c_lang.toFixed(1)+' / 英语 '+r.english.toFixed(1)+'</div>'+\n", fp);
    fputs("  '<div class=detail-line>总分 '+r.total.toFixed(1)+' · 均分 '+r.avg.toFixed(1)+' · 日期 '+esc(r.date||'')+'</div>';\n", fp);
    fputs("  document.getElementById('detailModal').hidden=false;}return;}\n", fp);
    fputs(" const ed0=e.target.getAttribute('data-edit');const ed=ed0?decodeURIComponent(ed0):null;\n", fp);
    fputs(" if(ed){const r=rows.find(x=>x.id===ed);if(r){\n", fp);
    fputs("  const set=(k,v)=>document.getElementById(k).value=v;\n", fp);
    fputs("  set('f_id',r.id);set('f_name',r.name);set('f_year',r.school_year||'2025-2026');\n", fp);
    fputs("  set('f_gender',r.gender);set('f_age',r.age);set('f_major',r.major);set('f_classno',r.classno);\n", fp);
    fputs("  set('f_math',r.math);set('f_c',r.c_lang);set('f_eng',r.english);set('f_date',r.date||todayISO());\n", fp);
    fputs("  document.getElementById('f_id').readOnly=true;\n", fp);
    fputs("  document.getElementById('formTitle').textContent='修改成绩';\n", fp);
    fputs("  document.getElementById('btnSave').textContent='保存修改';\n", fp);
    fputs("  document.getElementById('formModal').hidden=false;}return;}\n", fp);
    fputs(" const d0=e.target.getAttribute('data-del');const d=d0?decodeURIComponent(d0):null;\n", fp);
    fputs(" if(d&&confirm('确认删除学号 '+d+' 吗？所有访问者都会看到改动。')){await withWrite(()=>cloudDelete(d));}\n", fp);
    fputs("});\n", fp);
    fputs("document.getElementById('btnClose').onclick=()=>{document.getElementById('detailModal').hidden=true;};\n", fp);
    fputs("document.getElementById('btnAdd').onclick=()=>{\n", fp);
    fputs(" editingId=null;const set=(k,v)=>document.getElementById(k).value=v;\n", fp);
    fputs(" ['f_id','f_name','f_major','f_classno'].forEach(k=>set(k,''));\n", fp);
    fputs(" set('f_year','2025-2026');set('f_gender','男');set('f_age',20);\n", fp);
    fputs(" ['f_math','f_c','f_eng'].forEach(k=>set(k,0));set('f_date',todayISO());\n", fp);
    fputs(" document.getElementById('f_id').readOnly=false;\n", fp);
    fputs(" document.getElementById('formTitle').textContent='新增学生';\n", fp);
    fputs(" document.getElementById('btnSave').textContent='保存';\n", fp);
    fputs(" document.getElementById('formModal').hidden=false;document.getElementById('f_id').focus();};\n", fp);
    fputs("document.getElementById('btnCancel').onclick=()=>{document.getElementById('formModal').hidden=true;};\n", fp);
    fputs("document.getElementById('btnSave').onclick=async()=>{\n", fp);
    fputs(" const g=k=>document.getElementById(k).value.trim();\n", fp);
    fputs(" const id=g('f_id'),name=g('f_name'),sy=g('f_year');\n", fp);
    fputs(" if(!id||!name||!sy){alert('学号、姓名和学年不能为空');return;}\n", fp);
    fputs(" if(id.indexOf(',')>=0||name.indexOf(',')>=0||sy.indexOf(',')>=0){alert('不能包含英文逗号');return;}\n", fp);
    fputs(" if(rows.some(r=>r.id===id&&r.id!==editingId)){alert('学号已存在');return;}\n", fp);
    fputs(" const m=+g('f_math'),c=+g('f_c'),e2=+g('f_eng');\n", fp);
    fputs(" if(!(m>=0&&m<=100&&c>=0&&c<=100&&e2>=0&&e2<=100)){alert('成绩需在 0-100');return;}\n", fp);
    fputs(" const dt=g('f_date')||todayISO();\n", fp);
    fputs(" if(!/^\\d{4}-\\d{2}-\\d{2}$/.test(dt)){alert('日期格式应为 YYYY-MM-DD');return;}\n", fp);
    fputs(" const rec=calc({id:id,name:name,gender:g('f_gender')||'男',age:+g('f_age')||20,\n", fp);
    fputs("  major:g('f_major'),classno:g('f_classno'),school_year:sy,math:m,c_lang:c,english:e2,date:dt});\n", fp);
    fputs(" const ok=await withWrite(()=>cloudUpsert(rec));if(!ok)return;\n", fp);
    fputs(" document.getElementById('formModal').hidden=true;editingId=null;};\n", fp);
    fputs("document.getElementById('btnExport').onclick=()=>{\n", fp);
    fputs(" const head='id,name,gender,age,major,classno,school_year,math,c_lang,english,total,avg,date';\n", fp);
    fputs(" const lines=[head].concat(rows.map(r=>[r.id,r.name,r.gender,r.age,r.major,r.classno,r.school_year,"
          "r.math,r.c_lang,r.english,r.total,r.avg,r.date].join(',')));\n", fp);
    fputs(" const blob=new Blob(['\\ufeff'+lines.join('\\n')],{type:'text/csv;charset=utf-8'});\n", fp);
    fputs(" const a=document.createElement('a');a.href=URL.createObjectURL(blob);a.download='students.csv';a.click();\n", fp);
    fputs(" setTimeout(()=>URL.revokeObjectURL(a.href),1000);};\n", fp);

    /* 标签页切换 */
    fputs("document.querySelectorAll('.tab').forEach(b=>b.onclick=()=>{\n", fp);
    fputs(" document.querySelectorAll('.tab').forEach(x=>x.classList.toggle('active',x===b));\n", fp);
    fputs(" const t=b.getAttribute('data-tab');\n", fp);
    fputs(" ['dash','table','trend'].forEach(x=>document.getElementById('page-'+x).hidden=(x!==t));});\n", fp);

    /* 列设置 */
    fputs("function renderCols(){document.getElementById('colsGrid').innerHTML=COLS.map(c=>\n", fp);
    fputs(" '<label><input type=checkbox data-col='+c[0]+(visCols.indexOf(c[0])>=0?' checked':'')+'>'+c[1]+'</label>').join('');}\n", fp);
    fputs("document.getElementById('btnCols').onclick=()=>{renderCols();document.getElementById('colsModal').hidden=false;};\n", fp);
    fputs("document.getElementById('colsGrid').addEventListener('change',e=>{\n", fp);
    fputs(" const k=e.target.getAttribute('data-col');if(!k)return;\n", fp);
    fputs(" if(e.target.checked){if(visCols.indexOf(k)<0)visCols=COLS.map(c=>c[0]).filter(x=>x===k||visCols.indexOf(x)>=0);}\n", fp);
    fputs(" else{if(visCols.length<=1){e.target.checked=true;return;}visCols=visCols.filter(x=>x!==k);}\n", fp);
    fputs(" render();});\n", fp);
    fputs("document.getElementById('btnColsReset').onclick=()=>{visCols=COL_DEFAULT.slice();renderCols();render();};\n", fp);
    fputs("document.getElementById('btnColsClose').onclick=()=>{document.getElementById('colsModal').hidden=true;};\n", fp);
    fputs("applyPeriod('all');\n", fp);
    fputs("if(typeof WorkBuddyCloud==='undefined'){setSync('云端脚本加载失败：请检查网络后刷新',true);}\n", fp);
    fputs("else{cloud=WorkBuddyCloud.createWorkBuddyCloud(PUBLIC_CONFIG);loadCloud(false);\n", fp);
    fputs(" setInterval(()=>{const busy=['formModal','detailModal','batchAddModal','batchDelModal','colsModal'].some(id=>!document.getElementById(id).hidden);"
          "if(!busy&&!writing)loadCloud(true);},5000);}\n", fp);
    /* 自动更新：后台比对线上版本号，发现新版则跳到带版本号的 URL 强制刷新 */
    fputs("async function checkUpdate(){try{\n", fp);
    fputs(" const url=new URL(location.href);url.pathname='/report.html';\n", fp);
    fputs(" url.searchParams.set('_',String(Date.now()));\n", fp);
    fputs(" const res=await fetch(url.toString(),{cache:'no-store'});const text=await res.text();\n", fp);
    fputs(" const m=text.match(/const BUILD_ID=\"([^\"]+)\"/);\n", fp);
    fputs(" if(m&&m[1]!==BUILD_ID){const next=new URL(location.href);next.pathname='/report.html';\n", fp);
    fputs("  next.searchParams.set('v',encodeURIComponent(m[1]));location.replace(next.toString());}\n", fp);
    fputs(" }catch(e){}}\n", fp);
    fputs("setTimeout(checkUpdate,3000);\n", fp);
    fputs("</script>\n</body>\n</html>\n", fp);

    return fclose(fp) == 0;
}

