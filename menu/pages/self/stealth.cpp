#include "self/self.hpp"

#include "common/entity_data.hpp"
#include "common/lowest_is.hpp"
#include "wanted/wanted.hpp"

using namespace ol;

namespace {

bool invisible;
int32_t visibility; /* percent */
int32_t stepNoise;  /* percent */

void hide(const Entity &player, bool on) {
    constexpr int32_t opaque = 255;
    if (on) {
        menu::natives::entitySetAlpha.call(player, opaque * visibility / 100, 0);
    } else {
        menu::natives::entityResetAlpha.call(player);
    }
}

EntitySwitch hiding(invisible, hide);

constexpr IntRange noiseRange = {.min = 0, .max = 100, .step = 10, .initial = 100};

/* The game lets this grow back by itself, by about 2 % every frame and from at most one metre. In a vehicle it is the
 * noise of the vehicle. */
void quietenSteps(const Player &player) {
    const uintptr_t presence =
        stepNoise < noiseRange.max && !player.vehicle() ? dataOf(player, menu::addresses::pedPresence) : 0;
    if (!presence) {
        return;
    }
    const uintptr_t heard = presence + menu::values::presenceHeard.get();
    const auto noise = memory::read<float>(presence + menu::values::presenceNoise.get());
    const float limit = noise * static_cast<float>(stepNoise) / static_cast<float>(noiseRange.max);
    if (memory::read<float>(heard) > limit) {
        memory::write<float>(heard, limit);
    }
}

constexpr IntRange visibilityRange = {.min = 0, .max = 100, .step = 10, .initial = 0};

constexpr Setting settings[] = {
    {"invisible", invisible, false},
    {"invisible_alpha", visibility, visibilityRange},
    {"step_noise", stepNoise, noiseRange},
};

constexpr const OffsetId *alphaNeeds = needs<menu::natives::entitySetAlpha, menu::natives::entityResetAlpha>;

constexpr Item invisibleItems[] = {
    Toggle("隐匿模式", incognito)
        .needs(needs<incognitoNeeds>)
        .about("人们和警察忽视你，你永远不会得到通缉的明星"),
    Toggle("隐身", invisible)
        .needs(alphaNeeds)
        .about("只会改变你的外表；使用隐身模式，这样就没有人注意到您"),
    Number("可见度", visibility, visibilityRange, "%")
        .foundBy("alpha invisibility transparent")
        .partOf(invisible)
        .needs(alphaNeeds)
        .about("还能看到多少你的身影； 0%不算什么"),
};

constexpr Item stepNoiseItems[] = {
    Number("脚步噪音", stepNoise, noiseRange, "%")
        .shows(percentOfNormal)
        .needs(needs<addresses::entityObject, menu::addresses::pedPresence, menu::values::presenceHeard,
                     menu::values::presenceNoise>)
        .about("多远的地方别人就能听到你走路和跑步的声音； 100%是正常的，0%几乎没有"),
};

} // namespace

const Feature stealthFeature = {
    .settings = settings,
    .frame =
        [] {
            const Player player = Player::current();
            hiding.update(player);
            quietenSteps(player);
        },
};

const Rows invisibleRows = invisibleItems;
const Rows stepNoiseRows = stepNoiseItems;
