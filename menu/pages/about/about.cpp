#include "about/about.hpp"

#include "ol_build.hpp"

using namespace ol;

namespace {

constexpr Item items[] = {
    Info(version::menuName, [](TextWriter &out) { out.append(version::menu); }),
    Info("构建 ID", [](TextWriter &out) { out.append(version::build); }),
    Info("基础版本", [](TextWriter &out) { out.append(version::base); }),
    Info("游戏", [](TextWriter &out) { out.append(gameVersion()); }),
    Info("许可证", [](TextWriter &out) { out.append("MIT"); }),
};

} // namespace

void writeMenuVersion(TextWriter &out) {
    out.append("v", version::menu);
}

const Page aboutPage = {
    .title = "关于",
    .items = items,
    .note = writeMenuVersion,
};
