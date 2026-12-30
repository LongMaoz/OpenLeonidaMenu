#include "stats/stats.hpp"

#include "stats/bags.hpp"
#include "stats/character.hpp"
#include "stats/relationship.hpp"

using namespace ol;

namespace {

int32_t amount;
constexpr const char *amountNames[] = {"$1,000", "$10,000", "$100,000", "$1,000,000", "$10,000,000", nullptr};
constexpr int32_t amounts[] = {1'000, 10'000, 100'000, 1'000'000, 10'000'000};
static_assert(count(amountNames) == count(amounts) + 1, "one name for each amount");

/* Adds an amount in parts when it is more than the game accepts at once. */
class Deposit {
  public:
    void start(Account account, int64_t amount) {
        if (isBusy()) {
            showProblem("The last amount is still being added.");
            return;
        }
        account_ = account;
        left_ = amount;
        next_ = frameNumber();
    }

    [[nodiscard]] bool isBusy() const { return left_ > 0; }

    void update() {
        constexpr uint32_t framesBetween = 30;
        if (left_ <= 0 || frameNumber() < next_) {
            return;
        }
        const Player player = Player::current();
        const int64_t most = player.mostToAdd(account_);
        const int64_t part = left_ < most ? left_ : most;
        if (most <= 0) {
            stop("The bank account is full.");
        } else if (!player.addMoney(part, account_)) {
            stop("The game did not accept the money.");
        } else {
            left_ -= part;
            next_ = frameNumber() + framesBetween;
        }
    }

  private:
    void stop(const char *reason) {
        showProblem(reason);
        left_ = 0;
    }

    int64_t left_ = 0;
    uint32_t next_ = 0; /* frame */
    Account account_ = Account::Cash;
};

/* Gives back what the player spent. */
class MoneyLock {
  public:
    constexpr MoneyLock(Account account, const bool &on) : on_(on), account_(account) {}

    void update() {
        if (!on_) {
            kept_ = 0;
            return;
        }
        const Player player = Player::current();
        const int64_t money = player.money(account_);
        if (money >= kept_) {
            kept_ = money;
        } else if (money >= 0) {
            const int64_t missing = kept_ - money;
            const int64_t most = player.mostToAdd(account_);
            player.addMoney(missing < most ? missing : most, account_);
        }
    }

    /* When the player removes money on purpose. */
    void keep(int64_t money) { kept_ = money; }

  private:
    const bool &on_;
    int64_t kept_ = 0;
    Account account_;
};

Deposit deposit;
bool lockCash;
bool lockBank;
MoneyLock cash(Account::Cash, lockCash);
MoneyLock bank(Account::Bank, lockBank);

void take(Account account, MoneyLock &lock) {
    const Player player = Player::current();
    const int64_t money = player.money(account);
    const int64_t wanted = money < amounts[amount] ? money : amounts[amount];
    if (wanted > 0 && player.takeMoney(wanted, account)) {
        lock.keep(money - wanted);
    } else {
        showProblem("The game did not take the money.");
    }
}

void frame() {
    constexpr uint32_t lockFrames = 60;
    relationship::update();
    if (!deposit.isBusy()) {
        if (const int32_t found = bags::pickUp(); found > 0) {
            deposit.start(Account::Cash, found);
        }
    }
    deposit.update();
    if (frameNumber() % lockFrames == 0) {
        cash.update();
        bank.update();
    }
}

constexpr Setting settings[] = {
    {"lock_cash", lockCash, false},
    {"lock_bank", lockBank, false},
};

constexpr const OffsetId *moneyNeeds = needs<Player::moneyNeeds>;

constexpr Item characterItems[] = {
    Submenu("杰森", jasonPage).icon(icons::letterJ).about("生命值、耐力、健身、身体和形象"),
    Submenu("露西娅", luciaPage).icon(icons::letterL).about("生命值、耐力、健身、身体和形象"),
    Choice("关系", relationship::tier, relationship::tierNames)
        .icons(relationship::tierIcons)
        .onChange(relationship::changeTier)
        .needs(needs<relationshipNeeds>)
        .about("也更改以下几点"),
    Number("好感度", relationship::points, relationship::pointRange)
        .icon(icons::arrowUp)
        .onChange(relationship::changePoints)
        .needs(needs<relationshipNeeds>)
        .about("上面的阶段遵循以下几点"),
};

constexpr Item cashItems[] = {
    Choice("增加现金", amount, amountNames)
        .withoutPosition()
        .onConfirm([] { deposit.start(Account::Cash, amounts[amount]); })
        .needs(moneyNeeds)
        .about("×键增加了这么多；大量的东西分成几部分"),
    Choice("减少现金", amount, amountNames)
        .withoutPosition()
        .onConfirm([] { take(Account::Cash, cash); })
        .needs(moneyNeeds)
        .about("×键带走了这么多"),
    Choice("掉落一袋现金", amount, amountNames)
        .withoutPosition()
        .onConfirm([] { bags::drop(amounts[amount]); })
        .needs(needs<Player::moneyNeeds, bagNeeds>)
        .about("×键把一个包放在你面前；走过去拿钱"),
    Toggle("锁定现金", lockCash).foundBy("freeze").needs(moneyNeeds).about("回馈您所花费的钱"),
};

constexpr Item bankItems[] = {
    Choice("存入银行", amount, amountNames)
        .withoutPosition()
        .onConfirm([] { deposit.start(Account::Bank, amounts[amount]); })
        .needs(moneyNeeds)
        .about("×键增加了这么多；大量的东西分成几部分"),
    Choice("从银行取出", amount, amountNames)
        .withoutPosition()
        .onConfirm([] { take(Account::Bank, bank); })
        .needs(moneyNeeds)
        .about("×键带走了这么多"),
    Toggle("锁定银行", lockBank)
        .foundBy("freeze")
        .needs(moneyNeeds)
        .about("返还您从 BuckMe 账户中支出的费用"),
};

} // namespace

const Feature statsFeature = {.settings = settings, .frame = frame};

const Rows characterRows = characterItems;
const Rows cashRows = cashItems;
const Rows bankRows = bankItems;
