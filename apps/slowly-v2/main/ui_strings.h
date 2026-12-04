// main/ui_strings.h —— 所有用户可见的中文文案。
//
// 这是字体覆盖检查的唯一输入：`tools/gen_font.py --check` 扫这个文件里的字符串，
// 任何字符不在 tools/font_charset.txt 里都会让门禁失败。
// 加文案的顺序：先改这里 → 更新字符集 → 重新生成字体 → 再改界面代码。
#pragma once

#ifndef SLOWLY_EDITION
#define SLOWLY_EDITION "v2"
#endif
#ifndef SLOWLY_REVISION
#define SLOWLY_REVISION "0"
#endif
#ifndef SLOWLY_VERSION
#define SLOWLY_VERSION "v2.0"
#endif

// 主屏
#define PQ_TXT_HOME_TITLE   "工牌管家"
#define PQ_TXT_BATTERY      "电量"
#define PQ_TXT_WAKE_COUNT   "唤醒次数"
#define PQ_TXT_LAST_SLEEP   "上次睡眠"
#define PQ_TXT_SELF_CHECK   "硬件自检"
#define PQ_TXT_FOCUS        "番茄钟"
#define PQ_TXT_REPORT       "体检报告"
#define PQ_TXT_LEGACY       "旧演示"
#define PQ_TXT_FONT_PROBE   "字体探针"
#define PQ_TXT_HOME_HINT    "上下选择  确定进入  长按返回"
#define PQ_TXT_COMING_SOON  "即将推出"
#define PQ_TXT_TIMER        "定时器"
#define PQ_TXT_KEY          "按键"

// 自检关卡
#define PQ_TXT_DEEP_SLEEP   "深睡测试"
#define PQ_TXT_DURATION     "时长"
#define PQ_TXT_SECONDS      "秒"
#define PQ_TXT_SLEEPING     "正在入睡"
#define PQ_TXT_RELEASE_KEY  "请松开按键"
#define PQ_TXT_ERROR        "误差"
#define PQ_TXT_WAKE         "唤醒"
#define PQ_TXT_SLEPT        "睡了"
#define PQ_TXT_NO_PREVIOUS  "没有历史记录"
#define PQ_TXT_UNMEASURED   "时长不可测"
#define PQ_TXT_SLEEP_FAILED "入睡失败"
#define PQ_TXT_QUEST_HINT   "确定 入睡   长按 返回"

// 字体探针
#define PQ_TXT_COVERAGE     "覆盖"
#define PQ_TXT_MISSING      "缺字"
#define PQ_TXT_FONT_SAMPLE  "以上中文应正常显示"
#define PQ_TXT_BACK_HINT    "长按返回"
#define PQ_TXT_NO_MISSING   "无缺字"


// 自检关卡（M2）
#define PQ_TXT_LEVEL_DISPLAY "屏幕测试"
#define PQ_TXT_LEVEL_BACKLIGHT "背光测试"
#define PQ_TXT_LEVEL_I2C     "接口扫描"
#define PQ_TXT_LEVEL_BATTERY "电量计"
#define PQ_TXT_LEVEL_BUTTON  "按键测试"
#define PQ_TXT_PENDING       "待测"
#define PQ_TXT_PASS          "通过"
#define PQ_TXT_FAIL          "失败"
#define PQ_TXT_MANUAL        "人工确认"
#define PQ_TXT_NEXT          "下一个"
#define PQ_TXT_BRIGHTNESS    "亮度"
#define PQ_TXT_VOLTAGE       "电压"
#define PQ_TXT_DEVICES       "设备"
#define PQ_TXT_ALL_DONE      "全部完成"
#define PQ_TXT_CLICK_UP      "请单击上键"
#define PQ_TXT_CLICK_DOWN    "请单击下键"
#define PQ_TXT_CLICK_OK      "请单击确定"
#define PQ_TXT_LONG_OK       "请长按确定"
#define PQ_TXT_RELEASE       "请松开"
#define PQ_TXT_WHITE         "白色"
#define PQ_TXT_BLACK         "黑色"
#define PQ_TXT_RED           "红色"
#define PQ_TXT_GREEN         "绿色"
#define PQ_TXT_BLUE          "蓝色"
#define PQ_TXT_GRAYSCALE     "灰阶"
#define PQ_TXT_QUEST_REPORT  "自检报告"
#define PQ_TXT_RETEST        "确定重测"
#define PQ_TXT_UNMEASURED_ERR "读数不可信"


// 番茄钟（M4）
#define PQ_TXT_FOCUS_STAGE   "专注"
#define PQ_TXT_BREAK_STAGE   "休息"
#define PQ_TXT_REMAINING     "剩余"
#define PQ_TXT_MINUTES       "分"
#define PQ_TXT_START         "开始"
#define PQ_TXT_CONTINUE      "继续"
#define PQ_TXT_GIVE_UP       "放弃"
#define PQ_TXT_FOCUS_DONE    "专注完成"
#define PQ_TXT_BREAK_DONE    "休息结束"
#define PQ_TXT_COMPLETED     "已完成"
#define PQ_TXT_PAUSED        "已暂停"
#define PQ_TXT_FLASH_WARNING "整片烧录会重置报告"

#define PQ_TXT_HINT_START    "确定 开始   长按返回"
#define PQ_TXT_HINT_PAUSE    "确定 继续   长按上键 放弃"
#define PQ_TXT_HINT_BREAK    "确定 开始休息   长按返回"
#define PQ_TXT_HINT_DONE     "确定 完成   长按返回"
#define PQ_TXT_NEXT_STAGE   "下一步"
#define PQ_TXT_HINT_EXPORT  "确定 导出  长按返回"
#define PQ_TXT_EXPORTED     "已导出到串口"
#define PQ_TXT_HINT_IDLE    "上下 调整  长按上键 切换  确定 开始"
#define PQ_TXT_SHORT_MODE    "1 分钟短档"
#define PQ_TXT_LONG_MODE     "25/5 档"


// 音频关卡（M5）
#define PQ_TXT_LEVEL_SPEAKER "喇叭测试"
#define PQ_TXT_LEVEL_MIC     "麦克风测试"
#define PQ_TXT_LEVEL_LOOPBACK "回环测试"
#define PQ_TXT_SWEEP         "扫频中"
#define PQ_TXT_VOLUME        "音量"
#define PQ_TXT_ENERGY        "能量"
#define PQ_TXT_PEAK          "峰值"
#define PQ_TXT_RECORDING     "录音中"
#define PQ_TXT_PLAYING       "播放中"
#define PQ_TXT_TESTING       "测试中"
#define PQ_TXT_SPEAK_NOW     "请说话"
#define PQ_TXT_DUPLEX        "同时收发"
#define PQ_TXT_RECOGNIZABLE  "可辨认"
#define PQ_TXT_PRESS_OK_RUN  "确定 开始测试"
#define PQ_TXT_LEVEL_WIFI    "Wi-Fi 扫描"
#define PQ_TXT_WIFI_SETUP    "Wi-Fi 配网"
#define PQ_TXT_WAIT_PHONE    "等待手机连接"
#define PQ_TXT_AP_SSID       "热点 PQ-Setup"
#define PQ_TXT_OPEN_BROWSER  "手机浏览器打开"
#define PQ_TXT_CONNECTING    "连接中"
#define PQ_TXT_CONNECTED     "已连接"
#define PQ_TXT_CONNECT_FAILED "连接失败"
#define PQ_TXT_FILE_STORE  "文件"
#define PQ_TXT_RETRY       "请重试"
#define PQ_TXT_PHONE_READY "手机已连接"
#define PQ_TXT_SUBMIT_HINT "请在浏览器提交"
#define PQ_TXT_LAST_CONNECTED "上次已连接"
#define PQ_TXT_SCANNING      "扫描中"
#define PQ_TXT_LAST_RECORD   "上次记录"
#define PQ_TXT_AP_COUNT      "个 AP"
#define PQ_TXT_STRONGEST     "最强"

// 慢慢来
#define SLOWLY_TXT_TITLE        "慢慢来"
#define SLOWLY_TXT_TITLE_FULL   "慢慢来 · 释义有声"
#define SLOWLY_TXT_EDITION      "第二册"
#define SLOWLY_TXT_START_APP    "开始慢慢来"
#define SLOWLY_TXT_PRONOUNCE    "发音"
#define SLOWLY_TXT_MINUTES_LATER "%d 分钟后考我"
#define SLOWLY_TXT_START_TIMER  "开始计时"
#define SLOWLY_TXT_READ_WORD    "读出单词"
#define SLOWLY_TXT_SAY_MEANING  "说出中文"
#define SLOWLY_TXT_SPELL_WORD   "拼出这个单词"
#define SLOWLY_TXT_HINT         "提示"
#define SLOWLY_TXT_UNDO         "撤回"
#define SLOWLY_TXT_RIGHT        "对"
#define SLOWLY_TXT_WRONG        "错"
#define SLOWLY_TXT_HEARD        "听到"
#define SLOWLY_TXT_ANSWER       "答案"
#define SLOWLY_TXT_EXAMPLE      "例句"
#define SLOWLY_TXT_PAST         "过去式"
#define SLOWLY_TXT_PP           "过去分词"
#define SLOWLY_TXT_CONTINUE     "下一个"
#define SLOWLY_TXT_SLOWER       "再学一次"
#define SLOWLY_TXT_FINISHED     "这一份学完了"
#define SLOWLY_TXT_AGAIN        "再来一遍"
#define SLOWLY_TXT_NEXT_VERSION "去社区拿下一版"
#define SLOWLY_TXT_FLASH_HINT   "请到社区刷入新固件"
#define SLOWLY_TXT_SWITCH_WORD  "↑↓换词"
#define SLOWLY_TXT_STUDY_HINT   "↑发音 ↓计时 OK暂停 长按OK设置"
#define SLOWLY_TXT_TUCK         "暂停"
#define SLOWLY_TXT_SET_TIMER    "设置时间"
#define SLOWLY_TXT_SETTINGS     "设置"
#define SLOWLY_TXT_TIMER_ITEM   "计时"
#define SLOWLY_TXT_TIME_PLUS    "时间 +"
#define SLOWLY_TXT_TIME_MINUS   "时间 -"
#define SLOWLY_TXT_LOUDER       "大声"
#define SLOWLY_TXT_QUIETER      "小声"
#define SLOWLY_TXT_TRY          "试听"
#define SLOWLY_TXT_KEY_UP       "↑"
#define SLOWLY_TXT_KEY_DOWN     "↓"
#define SLOWLY_TXT_KEY_OK       "OK"
#define SLOWLY_TXT_KEY_LONG_OK  "长按OK"
#define SLOWLY_TXT_START        "开始"
#define SLOWLY_TXT_SETTINGS_HINT "↑↓选择  OK进入  长按OK返回"
#define SLOWLY_TXT_TIME_UP      "时间到了"
#define SLOWLY_TXT_WAKE_HINT    "按任意键继续"
#define SLOWLY_TXT_TIMER_HINT   "↑↓调整  OK返回"
#define SLOWLY_TXT_SLEEP_FAILED "入睡失败"
#define SLOWLY_TXT_RELEASE_KEY  "请松开按键"
#define SLOWLY_TXT_TEST_READ_PROMPT "请读出刚才的单词"
#define SLOWLY_TXT_TEST_READ_HINT   "读完按OK"
#define SLOWLY_TXT_NOT_YET          "还没到时间"
#define SLOWLY_TXT_CANCEL_TIMER     "取消计时"
#define SLOWLY_TXT_READ_REVEAL      "听一遍原音"
#define SLOWLY_TXT_READ_REVEAL_HINT "↑重听        OK继续"
#define SLOWLY_TXT_MEANING_HINT     "再按OK拼写"
#define SLOWLY_TXT_CONTINUE_HINT    "再按OK继续"
#define SLOWLY_TXT_COMPLETE_HINT    "↑↓选择  OK确认"
#define SLOWLY_TXT_ANY_KEY          "任意键返回"
#define SLOWLY_TXT_COVER_TAGLINE    "一次只面对一个词"
#define SLOWLY_TXT_START_HINT       "按任意键开始"
#define SLOWLY_TXT_SAY_PROMPT       "请说出它的中文"
#define SLOWLY_TXT_SAY_HINT         "说完按OK"
#define SLOWLY_TXT_SPELL_NAV2       "↑左  ↓右  长按↓换行\nOK放  长按OK撤"
#define SLOWLY_TXT_SPELL_NAV1       "↑左  ↓右\nOK放  长按OK撤"
#define SLOWLY_TXT_VOLUME       "音量"
#define SLOWLY_TXT_VOLUME_HINT  "↑↓调整  OK试听  长按OK返回"
#define SLOWLY_TXT_INDEX        "第 %d / %d 个"
#define SLOWLY_TXT_BATTERY      "电量"
#define SLOWLY_TXT_SEEN         "已复习"
#define SLOWLY_TXT_WORDS        "个词"
#define SLOWLY_TXT_RECORDING    "正在录音"
#define SLOWLY_TXT_PLEASE_WAIT  "请稍候"
#define SLOWLY_TXT_REMEMBERED   "记住了"
#define SLOWLY_TXT_FORGOT       "没记住"
#define SLOWLY_TXT_TEST_NOW     "现在就考"
#define SLOWLY_TXT_KEEP_WAITING "继续等"
#define SLOWLY_TXT_AWAKE        "已唤醒"
#define SLOWLY_TXT_RETRY        "再试一次"
#define SLOWLY_TXT_EXIT         "退出"
#define SLOWLY_TXT_BACK         "返回"
#define SLOWLY_TXT_PLAYING      "正在播放"
#define SLOWLY_TXT_SECONDS      "秒"
#define SLOWLY_TXT_MINUTES      "分钟"
#define SLOWLY_TXT_SPELL_OK     "拼写正确"
#define SLOWLY_TXT_SPELL_BAD    "拼写有误"
#define SLOWLY_TXT_PROGRESS     "学习进度"
#define SLOWLY_TXT_CONFIRM      "确认"
#define SLOWLY_TXT_CANCEL       "取消"
#define SLOWLY_TXT_DONE         "完成"
#define SLOWLY_TXT_CONTINUE_NEXT "继续"
#define SLOWLY_TXT_PREV         "上一词"
#define SLOWLY_TXT_NEXT         "下一词"

static const char *const PQ_UI_STRINGS[] = {
    PQ_TXT_HOME_TITLE, PQ_TXT_BATTERY, PQ_TXT_WAKE_COUNT, PQ_TXT_LAST_SLEEP,
    PQ_TXT_SELF_CHECK, PQ_TXT_FOCUS, PQ_TXT_REPORT, PQ_TXT_LEGACY,
    PQ_TXT_FONT_PROBE, PQ_TXT_HOME_HINT, PQ_TXT_COMING_SOON, PQ_TXT_TIMER, PQ_TXT_KEY,
    PQ_TXT_DEEP_SLEEP, PQ_TXT_DURATION, PQ_TXT_SECONDS, PQ_TXT_SLEEPING,
    PQ_TXT_RELEASE_KEY, PQ_TXT_ERROR, PQ_TXT_WAKE, PQ_TXT_SLEPT,
    PQ_TXT_NO_PREVIOUS, PQ_TXT_UNMEASURED, PQ_TXT_SLEEP_FAILED, PQ_TXT_QUEST_HINT,
    PQ_TXT_COVERAGE, PQ_TXT_MISSING, PQ_TXT_FONT_SAMPLE, PQ_TXT_BACK_HINT, PQ_TXT_NO_MISSING,
    PQ_TXT_LEVEL_DISPLAY, PQ_TXT_LEVEL_BACKLIGHT, PQ_TXT_LEVEL_I2C, PQ_TXT_LEVEL_BATTERY,
    PQ_TXT_LEVEL_BUTTON, PQ_TXT_PENDING, PQ_TXT_PASS, PQ_TXT_FAIL, PQ_TXT_MANUAL,
    PQ_TXT_NEXT, PQ_TXT_BRIGHTNESS, PQ_TXT_VOLTAGE, PQ_TXT_DEVICES, PQ_TXT_ALL_DONE,
    PQ_TXT_CLICK_UP, PQ_TXT_CLICK_DOWN, PQ_TXT_CLICK_OK, PQ_TXT_LONG_OK, PQ_TXT_RELEASE,
    PQ_TXT_WHITE, PQ_TXT_BLACK, PQ_TXT_RED, PQ_TXT_GREEN, PQ_TXT_BLUE, PQ_TXT_GRAYSCALE,
    PQ_TXT_FOCUS_STAGE, PQ_TXT_BREAK_STAGE, PQ_TXT_REMAINING, PQ_TXT_MINUTES,
    PQ_TXT_START, PQ_TXT_CONTINUE, PQ_TXT_GIVE_UP, PQ_TXT_FOCUS_DONE,
    PQ_TXT_BREAK_DONE, PQ_TXT_COMPLETED, PQ_TXT_PAUSED, PQ_TXT_FLASH_WARNING,
    PQ_TXT_HINT_START, PQ_TXT_HINT_PAUSE, PQ_TXT_HINT_BREAK, PQ_TXT_HINT_DONE, PQ_TXT_HINT_IDLE, PQ_TXT_NEXT_STAGE, PQ_TXT_HINT_EXPORT, PQ_TXT_EXPORTED,
    PQ_TXT_SHORT_MODE, PQ_TXT_LONG_MODE,
    PQ_TXT_QUEST_REPORT, PQ_TXT_RETEST, PQ_TXT_UNMEASURED_ERR,
    SLOWLY_TXT_TITLE, SLOWLY_TXT_TITLE_FULL, SLOWLY_TXT_EDITION,
    SLOWLY_TXT_START_APP, SLOWLY_TXT_PRONOUNCE,
    SLOWLY_TXT_MINUTES_LATER, SLOWLY_TXT_START_TIMER, SLOWLY_TXT_READ_WORD,
    SLOWLY_TXT_SAY_MEANING, SLOWLY_TXT_SPELL_WORD, SLOWLY_TXT_HINT,
    SLOWLY_TXT_UNDO, SLOWLY_TXT_RIGHT, SLOWLY_TXT_WRONG, SLOWLY_TXT_HEARD,
    SLOWLY_TXT_ANSWER, SLOWLY_TXT_EXAMPLE, SLOWLY_TXT_PAST, SLOWLY_TXT_PP,
    SLOWLY_TXT_CONTINUE, SLOWLY_TXT_SLOWER,
    SLOWLY_TXT_FINISHED, SLOWLY_TXT_AGAIN, SLOWLY_TXT_NEXT_VERSION,
    SLOWLY_TXT_FLASH_HINT, SLOWLY_TXT_SWITCH_WORD, SLOWLY_TXT_STUDY_HINT, SLOWLY_TXT_INDEX,
    SLOWLY_TXT_SET_TIMER, SLOWLY_TXT_TIME_UP, SLOWLY_TXT_WAKE_HINT, SLOWLY_TXT_TIMER_HINT,
    SLOWLY_TXT_SLEEP_FAILED, SLOWLY_TXT_RELEASE_KEY,
    SLOWLY_TXT_TEST_READ_PROMPT, SLOWLY_TXT_TEST_READ_HINT, SLOWLY_TXT_VOLUME,
    SLOWLY_TXT_VOLUME_HINT, SLOWLY_TXT_NOT_YET, SLOWLY_TXT_CANCEL_TIMER,
    SLOWLY_TXT_READ_REVEAL, SLOWLY_TXT_READ_REVEAL_HINT, SLOWLY_TXT_MEANING_HINT,
    SLOWLY_TXT_CONTINUE_HINT, SLOWLY_TXT_COMPLETE_HINT, SLOWLY_TXT_ANY_KEY,
    SLOWLY_TXT_COVER_TAGLINE, SLOWLY_TXT_START_HINT,
    SLOWLY_TXT_SAY_PROMPT, SLOWLY_TXT_SAY_HINT, SLOWLY_TXT_SPELL_NAV2,
    SLOWLY_TXT_SPELL_NAV1,
    SLOWLY_TXT_SETTINGS, SLOWLY_TXT_TIMER_ITEM, SLOWLY_TXT_TIME_PLUS, SLOWLY_TXT_TIME_MINUS,
    SLOWLY_TXT_LOUDER, SLOWLY_TXT_QUIETER, SLOWLY_TXT_TRY, SLOWLY_TXT_KEY_UP,
    SLOWLY_TXT_KEY_DOWN, SLOWLY_TXT_KEY_OK, SLOWLY_TXT_KEY_LONG_OK, SLOWLY_TXT_START,
    SLOWLY_TXT_SETTINGS_HINT, SLOWLY_TXT_TUCK,
    SLOWLY_TXT_BATTERY, SLOWLY_TXT_SEEN, SLOWLY_TXT_WORDS, SLOWLY_TXT_RECORDING,
    SLOWLY_TXT_PLEASE_WAIT, SLOWLY_TXT_REMEMBERED, SLOWLY_TXT_FORGOT,
    SLOWLY_TXT_TEST_NOW, SLOWLY_TXT_KEEP_WAITING, SLOWLY_TXT_AWAKE,
    SLOWLY_TXT_RETRY, SLOWLY_TXT_EXIT, SLOWLY_TXT_BACK, SLOWLY_TXT_PLAYING,
    SLOWLY_TXT_SECONDS, SLOWLY_TXT_MINUTES, SLOWLY_TXT_SPELL_OK, SLOWLY_TXT_SPELL_BAD,
    SLOWLY_TXT_PROGRESS, SLOWLY_TXT_CONFIRM, SLOWLY_TXT_CANCEL, SLOWLY_TXT_DONE,
    SLOWLY_TXT_CONTINUE_NEXT, SLOWLY_TXT_PREV, SLOWLY_TXT_NEXT,
};

#define PQ_UI_STRING_COUNT (sizeof(PQ_UI_STRINGS) / sizeof(PQ_UI_STRINGS[0]))










