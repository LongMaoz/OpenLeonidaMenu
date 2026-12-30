#include "vehicle/vehicle.hpp"

#include "common/bring_vehicle.hpp"
#include "vehicle/customize.hpp"
#include "vehicle/disguise.hpp"
#include "vehicle/engine_sound.hpp"
#include "vehicle/garage.hpp"
#include "vehicle/handling.hpp"
#include "vehicle/personal.hpp"
#include "vehicle/plate.hpp"
#include "vehicle/stance.hpp"
#include "vehicle/tuning.hpp"
#include "vehicle/ufo.hpp"

using namespace ol;

namespace {

int32_t dirt; /* percent */

/* The player's vehicle, or the last one. Says so when there is none. */
Vehicle vehicleToFix() {
    const Vehicle vehicle = Player::current().lastVehicle();
    if (!vehicle) {
        showProblem("Get in a vehicle first.");
    }
    return vehicle;
}

void repair() {
    if (const Vehicle vehicle = vehicleToFix()) {
        repairVehicle(vehicle);
    }
}

void wash() {
    dirt = 0;
    vehicleToFix().wash();
}

void setDirt() {
    menu::natives::vehicleSetDirt.call(Player::current().lastVehicle(), static_cast<float>(dirt) / 100.0F);
}

constexpr IntRange dirtRange = {.min = 0, .max = 100, .step = 10, .initial = 0};

constexpr Item quickFixItems[] = {
    Action("修复载具", repair)
        .foundBy("fix car")
        .needs(needs<Vehicle::repairNeeds>)
        .about("您乘坐的载具或最后一辆载具就像新的一样"),
    Action("翻正", [] { putUpright(vehicleToFix()); })
        .needs(needs<uprightNeeds>)
        .about("让您的载具恢复原状"),
};

constexpr Item getVehicleItems[] = {
    Submenu("所有载具", spawnPage)
        .foundBy("spawn cars")
        .icon(icons::carSport)
        .about("游戏中的每辆车，按类型分类"),
    Submenu("预设版本", looksPage)
        .icon(icons::carSport)
        .about("具有游戏赋予的颜色和零件的载具"),
    Toggle("驾驶 UFO", ufoOn)
        .onChange(switchUfo)
        .needs(needs<ufoNeeds>)
        .about("一架看起来像UFO的直升机；当你拥有它时，所有直升机都会保持沉默"),
    Choice("伪装我的载具", disguise::choice, disguise::names)
        .needs(needs<disguise::needs>)
        .about("它看起来像这个物体，但驱动一如既往"),
    Number("伪装高度", disguise::height, disguise::heightRange, " cm")
        .partOf([] { return disguise::choice != 0; })
        .needs(needs<disguise::needs>)
        .about("向上或向下移动对象，直到看起来正确为止"),
};

constexpr Item personalVehicleItems[] = {
    Action("设为我的个人载具", personal::choose)
        .foundBy("car")
        .needs(needs<personalNeeds>)
        .about("在地图上标记您的载具，以便您可以将其带到您身边"),
    Action("取来我的个人载具", personal::bring)
        .needs(needs<personalNeeds, bringVehicleNeeds>)
        .about("将其放在您附近的空闲位置；当它消失时，你又会得到同样的一个"),
    Action("遗忘我的个人载具", personal::forget)
        .needs(needs<personalNeeds>)
        .about("去除标记；载具停留在原处"),
};

constexpr Item customizeItems[] = {
    Submenu("部件", customizePage).icon(icons::wrench).about("车轮、车身、灯光、窗户和小东西"),
    Submenu("车漆", paintPage).icon(icons::toolbox).about("车库的颜色、饰面和油漆"),
    Submenu("姿态与轮毂", stancePage).about("它有多高，以及它的轮子如何站立"),
    Submenu("引擎音效", engineSoundPage).shows(writeEngineSound).about("您的载具听起来与另一辆车相似"),
};

constexpr Item plateItems[] = {
    Choice("车牌文字", plate::choice, plate::texts)
        .onConfirm(plate::useChoice)
        .needs(needs<plateNeeds>)
        .about("×键把它放在你的车牌上"),
    Action("自定义车牌", plate::typeOwn)
        .needs(needs<plateNeeds, typingNeeds>)
        .about("您上次使用的载具最多 8 个字母和数字"),
    Action("随机车牌", plate::useRandom)
        .needs(needs<menu::natives::vehicleRandomPlate>)
        .about("任何字母和数字"),
};

constexpr Item maxOutItems[] = {
    Toggle("最大性能", maxPerformance)
        .needs(needs<Vehicle::partNeeds>)
        .about("驾驶时最好的刹车、变速箱和涡轮增压器；然后它自己回来了"),
    Action("拉满附近载具", maxOutNearby)
        .foundBy("cars chrome")
        .needs(needs<Vehicle::partNeeds, nearbyNeeds>)
        .about("适用于 40 m 范围内所有其他载具的最佳零件和镀铬"),
};

constexpr Item cleanVehicleItems[] = {
    Action("修复引擎", [] { vehicleToFix().repairEngine(); })
        .foundBy("fix")
        .needs(needs<Vehicle::engineNeeds>)
        .about("仅发动机：留下凹痕"),
    Action("补满燃油与电量", [] { vehicleToFix().setFuel(1.0F); })
        .needs(needs<natives::vehicleSetFuel>)
        .about("充满的油箱或电池"),
    Action("清洗", wash).needs(needs<natives::vehicleWash>).about("去除所有污垢"),
    Number("污垢", dirt, dirtRange, "%")
        .onChange(setDirt)
        .needs(needs<menu::natives::vehicleSetDirt>)
        .about("您的载具有多脏"),
};

} // namespace

const Rows quickFixRows = quickFixItems;
const Rows getVehicleRows = getVehicleItems;
const Rows personalVehicleRows = personalVehicleItems;
const Rows customizeRows = customizeItems;
const Rows plateRows = plateItems;
const Rows maxOutRows = maxOutItems;
const Rows cleanVehicleRows = cleanVehicleItems;
