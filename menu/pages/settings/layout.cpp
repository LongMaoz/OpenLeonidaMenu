#include "settings/settings.hpp"

using namespace ol;

namespace {

constexpr Item items[] = {
    Choice("菜单样式", config.theme.style, menuStyleNames)
        .about("类别在左侧显示主页面及其旁边的行"),
    Section("大小"),
    Number("菜单大小", config.theme.scale, layout::scale, "%")
        .foundBy("scale")
        .about("使整个菜单变大或变小"),
    Number("菜单宽度", config.theme.width, layout::width).about("更宽为长名称留下更多空间"),
    Number("屏幕行数", config.theme.rows, layout::rows)
        .foundBy("max options")
        .about("同时最多；较长的页面滚动"),
    Number("标题栏高度", config.theme.header, layout::header)
        .shows(orOfTheme)
        .about("菜单顶部的图片"),
    Number("行高", config.theme.row, layout::row)
        .shows(orOfTheme)
        .about("较高的行更容易从远处阅读"),
    Number("圆角", config.theme.radius, layout::radius)
        .foundBy("radius")
        .shows(orOfTheme)
        .about("菜单的角有多圆； 0 是尖锐的"),
    Number("边框", config.theme.border, layout::border)
        .shows(orOfTheme)
        .foundBy("edge frame")
        .about("菜单周围的边缘有多厚； 0 表示没有"),
    Number("内分隔线", config.theme.innerLines, layout::border)
        .shows(orOfTheme)
        .foundBy("border")
        .about("标题下方、按钮上方有提示； 0 表示没有"),
    Section("位置"),
    Choice("屏幕位置", config.theme.anchor, anchorNames).foundBy("anchor").about("菜单在哪里"),
    Number("左右移动", config.theme.offsetX, layout::offsetX)
        .foundBy("horizontal offset")
        .about("菜单离平常位置有多远"),
    Number("上下移动", config.theme.offsetY, layout::offsetY)
        .foundBy("vertical offset")
        .about("菜单离平常位置有多远"),
    Section("显示"),
    Choice("按键提示", config.theme.hints, hintPlaceNames).about("显示按钮的作用"),
    Toggle("标题图片", config.theme.showsHeader).about("菜单顶部的图片"),
    Toggle("滚动条", config.theme.showsScrollbar).about("显示您在长页面上的位置"),
    Toggle("行图标", config.theme.showsIcons).about("行开头的小图片"),
    Toggle("菜单旁图片", config.theme.showsPictures).about("列表中的载具、武器和衣服"),
    Toggle("显示行说明", config.theme.showsExplanations).about("显示类似这样的文本"),
    Toggle("平滑滚动", config.theme.movesSmoothly).about("选择、页面和开关滑入到位"),
    Action("重置布局", resetLayout).about("此页面上的所有内容都会返回到其第一个值"),
};

} // namespace

const Page layoutPage = {.title = "布局", .items = items};
