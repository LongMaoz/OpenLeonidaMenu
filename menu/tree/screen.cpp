#include "tree/tree.hpp"

#include "misc/colours.hpp"
#include "misc/misc.hpp"

using namespace ol;

namespace {

constexpr Part cameraParts[] = {
    cameraRows, Section("我的视角"), myViewRows, Section("抖动"), shakeRows,
};
Page cameraPage = {.title = "视角"};

constexpr Part hudParts[] = {
    hudRows,
    mapRows,
};
Page hudPage = {.title = "HUD 与地图"};

constexpr Part pictureParts[] = {
    pictureRows,
    Submenu("颜色", coloursPage).about("整个画面的另一种样子，比如黑白"),
    Section("关闭"),
    cleanPictureRows,
};
Page picturePage = {.title = "画面"};

constexpr Part effectsParts[] = {
    screenEffectRows,
};
Page effectsPage = {.title = "画面效果"};

constexpr Part screenParts[] = {
    Submenu("视角", cameraPage).about("自由视角、第一人称、视野和抖动"),
    Submenu("HUD 与地图", hudPage).about("游戏屏幕上显示的内容及其小地图"),
    Submenu("屏幕数值", overlayPage).about("帧速率、温度和警察"),
    Submenu("ESP", espPage).about("标记人、动物和载具，也在墙后标记"),
    Submenu("画面", picturePage).about("亮度、颜色和清晰度以及要关闭的效果"),
    Submenu("画面效果", effectsPage).about("夜视、线框、醉酒等"),
    Submenu("电台与我的音乐", radioPage).about("电台、他们的歌曲以及您自己的歌曲"),
};

} // namespace

Page screenTree = {.title = "画面与声音"};

namespace {

constexpr ArrangedPage pages[] = {
    {cameraPage, cameraParts},   {hudPage, hudParts},       {picturePage, pictureParts},
    {effectsPage, effectsParts}, {screenTree, screenParts},
};

} // namespace

const ArrangedPages screenPages = pages;
