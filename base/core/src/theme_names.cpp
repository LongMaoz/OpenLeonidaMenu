#include "ol/overlay.hpp"
#include "ol/theme.hpp"

namespace ol {

const char *const coloredPartNames[] = {
    "标题栏",
    "标题",
    "所选行，左侧",
    "所选行，右侧",
    "选定的行、边缘",
    "所选行：文本",
    "所选行：值",
    "所选行：控件",
    "背景",
    "Options",
    "价值观",
    "Controls",
    "图标",
    "标题",
    "标题旁边的线条",
    "禁用行",
    "按钮栏",
    "按钮栏：文字",
    "解释",
    "说明： 文字",
    "留言",
    "边框和线条",
    nullptr,
};
const char *const fontNames[] = {
    "主题的", "浓缩", "常规的",  "大胆的",        "桑斯",  "无粗体",
    "书",         "机器",   "标题", "手写", nullptr,
};

static_assert(count(coloredPartNames) == coloredPartCount + 1, "every part needs a name");
static_assert(count(fontNames) == static_cast<int32_t>(TextFont::Handwriting) + 3, "every font needs a name");

} // namespace ol
