#include "particles/particles.hpp"

using namespace ol;

namespace {

/* The parts of a person. */
namespace bones {

constexpr uint32_t body = 0;
constexpr uint32_t head = 0x34c53e77;
constexpr uint32_t rightHand = 0xb35aba83;
constexpr uint32_t leftHand = 0xa49bbd43;
constexpr uint32_t rightFoot = 0xafce3373;

} // namespace bones

/* Effects that end by themselves. */
constexpr Particle bursts[] = {
    cashBurst,
    Particle::named("exp_air_flashbang", "exp_core"),
    Particle::named("exp_grd_barrel", "exp_core"),
    bloodMist,
    Particle::named("ent_sht_sparks", "ent_core"),
    Particle::named("exp_grd_firework", "exp_core"),
    Particle::named("ent_sht_feathers", "ent_core"),
    Particle::named("exp_water", "exp_core"),
    Particle::named("ent_dst_cash", "ent_core"),
};
constexpr const char *burstNames[] = {
    "现金爆散", "闪光弹", "油桶爆炸", "血雾",  "火花",
    "烟花",   "羽毛",  "水花",  "现金碎片", nullptr,
};
static_assert(count(burstNames) == count(bursts) + 1, "one name for each effect");

constexpr uint32_t burstBones[] = {bones::head, bones::rightHand, bones::leftHand, bones::rightFoot, bones::body};
constexpr const char *burstBoneNames[] = {"头部", "右手", "左手", "右脚", "身体", nullptr};

/* Effects that go on. Their names begin with "Off". */
constexpr Particle loops[] = {
    Particle::named("ent_amb_fire_torch", "ent_core_amb"),
    Particle::named("ent_amb_electric_crackle", "ent_core_amb"),
    Particle::named("ent_amb_fire_smoke_plume", "ent_core_amb"),
    Particle::named("ent_amb_electric_sparks", "ent_core_amb"),
    Particle::named("ent_amb_fire_flare", "ent_core_amb"),
    Particle::named("ent_amb_fire_sparkler", "ent_core_amb"),
    Particle::named("ent_amb_fire_bonfire", "ent_core_amb"),
    Particle::named("ent_amb_steam_vent", "ent_core_amb"),
    Particle::named("ent_amb_snowmachine", "ent_core_amb"),
    Particle::named("ent_amb_insects_fireflies", "ent_core_amb"),
    Particle::named("ent_amb_insects_butterflies_v1", "ent_core_amb"),
    Particle::named("ent_amb_insects_bees", "ent_core_amb"),
    Particle::named("ent_amb_fire_falling_embers", "ent_core_amb"),
    Particle::named("ent_amb_fountain_jet", "ent_core_amb"),
    Particle::named("ent_amb_veg_falling_leaves_maple", "ent_core_amb"),
};
constexpr const char *loopNames[] = {
    "关闭",  "火焰",      "闪电",   "烟雾", "火花", "信号弹",    "仙女棒", "篝火", "蒸汽",
    "雪", "萤火虫", "蝴蝶", "蜜蜂",  "余烬", "喷泉", "落叶",   nullptr,
};
static_assert(count(loopNames) == count(loops) + 2, "one name for each effect");
constexpr const Particle &fire = loops[0];

constexpr Particle exhausts[] = {
    Particle::named("veh_exhaust_backfire", "veh_core"),
    Particle::named("veh_exhaust_nitrous", "veh_core"),
    Particle::named("veh_exhaust_coal_roll", "veh_core"),
    Particle::named("veh_plane_afterburner", "veh_core"),
};
constexpr const char *exhaustNames[] = {
    "关闭", "回火爆响", "氮气火焰", "黑烟", "加力尾焰", nullptr,
};
static_assert(count(exhaustNames) == count(exhausts) + 2, "one name for each effect");
constexpr int32_t backfire = 1;
constexpr int32_t coalRoll = 3;

constexpr const char *targetNames[] = {"我", "我的目标", "我的载具", nullptr};
constexpr int32_t onMe = 0;
constexpr int32_t onAimed = 1;
constexpr int32_t onVehicle = 2;

constexpr uint32_t wheelBones[] = {0xc5632281, 0x07f7a965, 0x6512e1d6, 0x638be088};
constexpr uint32_t exhaustBones[] = {0x80116e55, 0xb5a13fd0, 0xfee4d256, 0x111776bb};
constexpr uint32_t bodyBones[] = {bones::head, bones::rightHand, bones::leftHand};
constexpr ParticlePlacing behind = {.offset = {.y = -2.4F, .z = 0.35F}, .rotation = {.z = 180.0F}};

int32_t burst;
int32_t burstBone;
int32_t burstTarget;
bool repeat;
float repeatEvery; /* seconds */
int32_t scale;     /* percent */
int32_t color;
int32_t bodyEffect;
int32_t wheelEffect;
int32_t exhaustEffect;
int32_t aimedEffect;
int32_t vehicleEffect;
int32_t placedEffect;

ParticleLoop bodyLoop(bodyBones);
ParticleLoop riderLoop(bodyBones);
ParticleLoop wheelLoop(wheelBones);
ParticleLoop exhaustLoop(exhaustBones, behind);
ParticleLoop aimedLoop;
ParticleLoop vehicleLoop;

Entity aimed;       /* the last person, vehicle or object the player aimed at */
bool isBurstWanted; /* it is shown when its file is there */
bool isPlaceWanted;
float sinceBurst;

const Particle *chosen(int32_t choice) {
    return choice > 0 ? &loops[choice - 1] : nullptr;
}

float effectScale() {
    return static_cast<float>(scale) / 100.0F;
}

Entity targetOfBurst() {
    switch (burstTarget) {
    case onMe:
        return Player::current();
    case onAimed:
        return aimed;
    case onVehicle:
        return Player::current().lastVehicle();
    default:
        return {};
    }
}

void showBurst() {
    const Particle &particle = bursts[burst];
    if (!loadParticles(particle.file)) {
        return;
    }
    isBurstWanted = false;
    if (const Entity target = targetOfBurst()) {
        burstParticle(particle, target, burstTarget == onVehicle ? bones::body : burstBones[burstBone], effectScale());
    }
}

void repeatBurst() {
    sinceBurst += frameSeconds();
    if (repeat && sinceBurst >= repeatEvery) {
        sinceBurst = 0.0F;
        isBurstWanted = true;
    }
}

void watchAim() {
    constexpr float reach = 150.0F;
    RayEnd end;
    if (padInput().isHeld(buttons::l2) && !Player::current().vehicle() && cameraRay(reach, end) && end.entity) {
        aimed = end.entity;
    }
}

/* Some pops each time the accelerator is let go. */
void popExhaust(const Vehicle &vehicle) {
    constexpr int32_t popsEachTime = 3;
    constexpr uint32_t framesBetween = 5;
    static int32_t pops;
    if ((padInput().released & buttons::r2) != 0) {
        pops = popsEachTime;
    }
    if (pops == 0 || frameNumber() % framesBetween != 0 || !loadParticles(exhausts[0].file)) {
        return;
    }
    pops--;
    for (const uint32_t bone : exhaustBones) {
        if (boneOf(vehicle, bone) >= 0) {
            burstParticle(exhausts[backfire - 1], vehicle, bone, effectScale());
        }
    }
}

void updateExhaust(const Vehicle &vehicle) {
    const bool isOn = exhaustEffect > backfire && (exhaustEffect != coalRoll || padInput().isHeld(buttons::r2));
    exhaustLoop.update(isOn ? &exhausts[exhaustEffect - 1] : nullptr, vehicle, effectScale(), color);
    if (exhaustEffect == backfire && vehicle) {
        popExhaust(vehicle);
    }
}

/* Effects that stay where the player was. The oldest one makes room for a new one. */
class PlacedEffects {
  public:
    void add(const Particle &particle, const Vec3 &position) {
        stopParticle(numbers_[next_]);
        numbers_[next_] = placeParticle(particle, position, effectScale(), color);
        next_ = (next_ + 1) % count(numbers_);
    }

    void removeAll() {
        for (int32_t &number : numbers_) {
            stopParticle(number);
            number = 0;
        }
    }

  private:
    int32_t numbers_[8] = {};
    int32_t next_ = 0;
};

PlacedEffects placedEffects;

void placeHere() {
    const Particle *particle = chosen(placedEffect);
    if (!particle) {
        isPlaceWanted = false;
    } else if (loadParticles(particle->file)) {
        placedEffects.add(*particle, Player::current().position());
        isPlaceWanted = false;
    }
}

void frame() {
    const Player player = Player::current();
    if (!player) {
        return;
    }
    if (aimedEffect != 0 || burstTarget == onAimed) {
        watchAim();
    }
    repeatBurst();
    if (isBurstWanted) {
        showBurst();
    }
    if (isPlaceWanted) {
        placeHere();
    }
    const Vehicle vehicle = player.vehicle();
    bodyLoop.update(chosen(bodyEffect), player, effectScale(), color);
    riderLoop.update(ghostRider ? &fire : nullptr, player, effectScale(), color);
    wheelLoop.update(ghostRider ? &fire : chosen(wheelEffect), vehicle, effectScale(), color);
    vehicleLoop.update(chosen(vehicleEffect), vehicle, effectScale(), color);
    aimedLoop.update(chosen(aimedEffect), aimed, effectScale(), color);
    updateExhaust(vehicle);
}

constexpr IntRange scaleRange = {.min = 20, .max = 300, .step = 10, .initial = 100};
constexpr FloatRange repeatRange = {.min = 0.2F, .max = 5.0F, .step = 0.1F, .initial = 1.0F, .decimals = 1};

const Setting settings[] = {
    {"ghost_rider", ghostRider, false},
    {"fx_burst", burst, burstNames, 0},
    {"fx_burst_on", burstBone, burstBoneNames, 4},
    {"fx_body", bodyEffect, loopNames, 0},
    {"fx_wheels", wheelEffect, loopNames, 0},
    {"fx_exhaust", exhaustEffect, exhaustNames, 0},
    {"fx_vehicle", vehicleEffect, loopNames, 0},
    {"fx_size", scale, scaleRange},
    {"fx_seconds", repeatEvery, repeatRange},
    {"fx_color", color, particleColors, 0},
};

constexpr const OffsetId *effectNeeds = needs<particleNeeds>;

constexpr Item moreParticleItems[] = {
    Choice("开启短时效果", burstTarget, targetNames).about("我的目标：无论你用 L2 瞄准谁或什么"),
    Toggle("重复短时效果", repeat)
        .foundBy("one-shot fx loop")
        .needs(effectNeeds)
        .about("一次又一次地展示"),
    Number("重复间隔", repeatEvery, repeatRange, " 秒").partOf(repeat).about("两次短暂效应之间的时间"),
    Choice("对目标施加效果", aimedEffect, loopNames)
        .foundBy("looped fx")
        .needs(needs<particleNeeds, cameraRayNeeds>)
        .about("停留在您使用 L2 瞄准的任何人或任何物体上，直到您选择“关闭”"),
    Choice("对我的载具施加效果", vehicleEffect, loopNames)
        .foundBy("looped fx car")
        .needs(effectNeeds)
        .about("保持打开状态，直到您选择“关闭”"),
    Choice("效果颜色", color, particleColors)
        .color([](const Item & /*item*/) { return particleColorAt(color); })
        .needs(needs<natives::particleColor>)
        .about("效果持久；不是每个人都能改变它的颜色"),
    Choice("在此留下效果", placedEffect, loopNames)
        .foundBy("place looped fx")
        .onConfirm([] { isPlaceWanted = true; })
        .needs(needs<particleNeeds, natives::particlePlace>)
        .about("×键把它放在你站的地方，它就留在那里；最多 8 个"),
    Action("清除我留下的效果", [] { placedEffects.removeAll(); })
        .foundBy("delete fx")
        .needs(needs<natives::particleStop>)
        .about("所有来自的 在这里留下效果"),
};

constexpr Item particleItems[] = {
    Choice("短时效果", burst, burstNames)
        .foundBy("one-shot fx")
        .onConfirm([] { isBurstWanted = true; })
        .needs(effectNeeds)
        .about("十字显示一次"),
    Choice("身体部位", burstBone, burstBoneNames).about("短期效果出现在您的什么部位"),
    Choice("对我身体施加效果", bodyEffect, loopNames)
        .foundBy("looped fx")
        .needs(effectNeeds)
        .about("留在您的头上和手上，直到您选择“关闭”"),
    Choice("车轮轨迹", wheelEffect, loopNames)
        .needs(effectNeeds)
        .about("载具的车轮将其抛在身后"),
    Choice("排气效果", exhaustEffect, exhaustNames)
        .needs(effectNeeds)
        .about("当你松开 R2 时，会发生适得其反的情况；煤炭在你握着的时候滚动"),
    Number("效果大小", scale, scaleRange, "%")
        .foundBy("fx scale")
        .about("对于本页的所有效果； 100%是正常的"),
};

} // namespace

bool ghostRider;

const Feature particlesFeature = {
    .settings = settings,
    .frame = frame,
    .stop =
        [] {
            isPlaceWanted = false;
            isBurstWanted = false;
            placedEffects.removeAll();
            return true;
        },
};

const Rows moreParticleRows = moreParticleItems;
const Rows particleRows = particleItems;
