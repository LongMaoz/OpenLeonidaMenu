#include "tree/tree.hpp"

using namespace ol;

namespace {

constexpr Item items[] = {
    Submenu("快捷入口", quickAccessPage)
        .icon(icons::star)
        .about("现在播放的内容、您上次使用的内容以及您添加的行"),
    Submenu("玩家", playerTree).icon(icons::heart).about("生命值、食物、跑步、飞行和力量"),
    Submenu("警察与潜行", policeTree)
        .icon(icons::policeStation)
        .about("想要的水平，以及其他人看到和听到你的程度"),
    Submenu("载具", vehiclesTree).foundBy("cars").icon(icons::car).about("获取、更改、修复和驱动它们"),
    Submenu("武器", weaponsTree).icon(icons::gun).about("获取并更换枪支，瞄准更好，射击更多"),
    Submenu("传送", teleportTree).icon(icons::pin).about("您自己的地点、地图、建筑物和收藏品"),
    Submenu("世界", worldTree).icon(icons::umbrella).about("天气、时间、水流、交通和重力"),
    Submenu("人物", peopleTree).icon(icons::people).about("保镖、敌人和你身边的人"),
    Submenu("服装与外观", looksTree)
        .icon(icons::hanger)
        .about("服装、头发、脸部、纹身，或者是其他人"),
    Submenu("动作", animationsTree).icon(icons::person).about("舞蹈、动作以及与某人相关的事情"),
    Submenu("剧情与进度", storyTree).icon(icons::trophy).about("任务、金钱以及你的保存中的内容"),
    Submenu("物体与特效", objectsTree)
        .icon(icons::backpack)
        .about("添加、移动和移除物体，并生成火焰和烟雾"),
    Submenu("画面与声音", screenTree).icon(icons::screen).about("视角、地图、图片、收音机和您自己的音乐"),
    Submenu("设置", settingsTree).icon(icons::toolbox).about("菜单的外观和工作原理"),
};

} // namespace

const Page mainPage = {.title = "主菜单", .items = items};

void arrangePages() {
    constexpr const ArrangedPages *all[] = {
        &playerPages, &policePages, &vehiclesPages,   &weaponsPages, &teleportPages, &worldPages,    &peoplePages,
        &looksPages,  &storyPages,  &animationsPages, &objectsPages, &screenPages,   &settingsPages,
    };
    arrange(all);
}
