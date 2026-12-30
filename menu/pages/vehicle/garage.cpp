#include "vehicle/garage.hpp"

#include "common/saved_list.hpp"
#include "vehicle/saved_car.hpp"
#include "vehicle/vehicle.hpp"

using namespace ol;

namespace {

constexpr IntRange banks = {.min = 1, .max = 10, .step = 1, .initial = 1};
constexpr IntRange slots = {.min = 1, .max = 10, .step = 1, .initial = 1};

int32_t bank;
int32_t slot;
SavedCar cars[banks.max * slots.max];

void spawn(int32_t place) {
    static VehiclePart room[mostWornParts];
    spawnVehicle(cars[place].model(), {}, cars[place].parts(room));
}

bool hasVehicle() {
    if (!Player::current().lastVehicle()) {
        showProblem("Get in a vehicle first.");
        return false;
    }
    return true;
}

void write(TextWriter &out, int32_t place) {
    const VehicleInfo *const info = infoOf(cars[place].model());
    out.append(info ? nameOf(*info) : "A vehicle");
}

constinit SavedList<count(cars)> list({
    .useName = "Get it",
    .saveName = "Save the vehicle I have now",
    .saveAbout = "Keeps it with its parts and paint in the settings of the menu",
    .use = spawn,
    .save = [](int32_t place) { cars[place].save(Player::current().lastVehicle()); },
    .clear = [](int32_t place) { cars[place].clear(); },
    .isEmpty = [](int32_t place) { return cars[place].isEmpty(); },
    .canSave = hasVehicle,
    .write = write,
    .useNeeds = needs<vehicleNeeds, Vehicle::partNeeds>,
    .saveNeeds = needs<Vehicle::partNeeds>,
});

constexpr Page savedVehiclesPage = {
    .title = "已保存载具",
    .items = list.rows(),
    .opened = [](const Page & /*page*/) { list.open(); },
    .hasFixedRows = true,
};

void writeChosen(TextWriter &out) {
    list.write(out, ((bank - 1) * slots.max) + slot - 1);
}

/* --- Settings -------------------------------------------------------------------------------- */

constexpr SlotKeys<count(cars)> keys("garage");
constexpr SlotKeys<count(cars)> nameKeys("garage_name");

template <typename T, T... i> struct Settings {
    // NOLINTNEXTLINE(readability-identifier-naming): a constant, which the linter does not see in a template
    static constexpr Setting table[] = {
        {"garage_bank", bank, banks},
        {"garage_slot", slot, slots},
        {keys.text[i], cars[i].numbers()}...,
        {nameKeys.text[i], list.name(i)}...,
    };
};

using AllSettings = __make_integer_seq<Settings, int32_t, count(cars)>;

constexpr Item savedItem = Submenu("已保存载具", savedVehiclesPage)
                               .foundBy("garage cars")
                               .id("all_saved_cars")
                               .about("连同他们的零件和油漆，也在重新启动后");

constexpr Item savedItems[] = {savedItem};

constexpr Item bankItems[] = {
    Number("银行", bank, banks).about("保镖使用一组：你的 10 辆载具，按照你保存的顺序排列"),
    Number("车位", slot, slots).about("首先是银行的载具"),
    Info("在此车位", writeChosen).about("你的保镖乘坐的第一辆车"),
    savedItem,
};

} // namespace

const Feature garageFeature = {.settings = AllSettings::table};

const Rows savedVehicleRows = savedItems;

const Page garagePage = {.title = "选择已保存载具", .items = bankItems};

GarageVehicle garageVehicle(int32_t turn) {
    static VehiclePart room[mostWornParts];
    const SavedCar *filled[slots.max] = {};
    int32_t filledCount = 0;
    for (int32_t i = 0; i < slots.max; i++) {
        const int32_t place = (slot - 1 + i) % slots.max;
        const SavedCar &car = cars[((bank - 1) * slots.max) + place];
        if (!car.isEmpty()) {
            filled[filledCount++] = &car;
        }
    }
    if (filledCount == 0) {
        return {};
    }
    const SavedCar &car = *filled[turn % filledCount];
    return {.model = car.model(), .parts = car.parts(room)};
}

void writeGarageSlot(TextWriter &out) {
    writeChosen(out);
}
