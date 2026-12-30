#include "core/shortcuts.hpp"
#include "core/i18n.hpp"

#include "core/notice.hpp"
#include "core/pins.hpp"
#include "core/search.hpp"
#include "core/used_last.hpp"
#include "core/wheel.hpp"
#include "core/wheel_rows.hpp"

namespace ol {

bool isInMenu(const Feature &feature) {
    for (const Feature *each : menuDefinition.features) {
        if (each == &feature) {
            return true;
        }
    }
    return false;
}

namespace {

void discardGoneRowsOf(RowPaths &paths) {
    for (int32_t i = paths.size() - 1; i >= 0; i--) {
        if (isGone(paths.at(i))) {
            paths.remove(i);
        }
    }
}

} // namespace

void discardGoneRows() {
    discardGoneRowsOf(quickAccessPaths());
    discardGoneRowsOf(usedPaths());
    discardGoneRowsOf(pinnedPaths());
    for (int32_t page = 0; page < wheelPageCount; page++) {
        discardGoneRowsOf(wheelRows.on(page));
    }
    for (int32_t i = 0; i < hotkeyButtons.size(); i++) {
        if (const RowPath path = hotkeyPath(i); path && isGone(path)) {
            setHotkey(i, {});
        }
    }
}

/* --- Rows in another place ------------------------------------------------------------------- */

void RowCopy::update(const RowPath &from) {
    if (isThere && path == from) {
        if (looksUp) {
            openUnseen(*looksUp);
        }
        if (own.item && !sameText(label, own.item->label())) {
            TextWriter(label).append(own.item->label()); /* such as the name of a slot */
        }
        return;
    }
    path = from;
    const OpenedRow found = openRow(path);
    isThere = found && found.on.isSteady;
    looksUp = nullptr;
    own = {};
    if (!isThere) {
        TextWriter(label).append(path.name(), zh(" (gone)"));
        item = Info(label, nullptr);
        picture = {};
        return;
    }
    const Page &page = *found.on.page;
    TextWriter(label).append(found.item->label());
    item = found.item->named(label).thereWhile(nullptr); /* the player can only take off what is shown */
    picture = page.picture ? page.picture(*found.item) : Texture{};
    looksUp = page.hasFixedRows ? &page : nullptr;
    if (!found.on.isShared) {
        own = {.page = &page, .item = found.item};
    }
}

bool isUsedAtOnce(const Item &item) {
    const ItemKind kind = item.kind();
    return kind == ItemKind::Action || kind == ItemKind::Toggle || kind == ItemKind::Choice ||
           kind == ItemKind::Submenu || item.confirmFunction();
}

bool isKindToAdd(const Item &item) {
    return item.kind() == ItemKind::Number || item.kind() == ItemKind::Decimal || isUsedAtOnce(item);
}

namespace {

UsedRow resultOf(ItemUse use) {
    switch (use) {
    case ItemUse::Changed:
        return UsedRow::Changed;
    case ItemUse::Acted:
        return UsedRow::Acted;
    case ItemUse::Nothing:
        return UsedRow::Nothing;
    }
    return UsedRow::Nothing;
}

} // namespace

RowUse useRowAt(const RowPath &path) {
    const OpenedRow found = openRow(path);
    if (!found) {
        return {};
    }
    if (!found.item->isAvailable()) {
        return {.result = UsedRow::Unavailable};
    }
    if (found.item->kind() == ItemKind::Submenu && !found.item->confirmFunction()) {
        const FoundPage page = openPage(path.text);
        return {.result = page.page ? UsedRow::Opens : UsedRow::Gone, .page = page};
    }
    const RowPath used = usedPathOf(path, {.page = found.on.page, .item = found.item});
    const UsedRow result = resultOf(useItem(*found.item));
    if (result != UsedRow::Nothing) {
        noteUse(used);
    }
    return {.result = result, .item = found.item};
}

/* --- Adding a row ---------------------------------------------------------------------------- */

namespace {

RowPath added; /* the row that the page is about */
bool isAtOnce;
bool isOnQuickAccess;
bool isPinned;
char addedLabel[64];
char title[80];
char pinLabel[96];

const Page *requestedPage;
bool isBackRequested;

constexpr const char *notForNumbers = "Not for a number";

void changeList(RowPaths &paths, bool isOn, const char *full) {
    if (!isOn) {
        paths.remove(paths.find(added));
    } else if (!paths.add(added)) {
        showNotice(full);
    }
}

/* Some rows have another one added in their place. */
OpenedRow openAddedRow() {
    const OpenedRow row = openRow(added);
    const TextFunction writeWay = row ? row.item->addedItem() : TextFunction();
    if (!writeWay) {
        return row;
    }
    char way[RowPath::capacity];
    TextWriter out(way);
    writeWay(out, *row.item);
    const RowPath path = added.parent().with(way);
    const OpenedRow other = openRow(path);
    if (!other || !other.on.isSteady) {
        return openRow(added);
    }
    added = path;
    return other;
}

void showsHotkey(TextWriter &out) {
    const int32_t index = findHotkey(added);
    if (!isAtOnce) {
        out.append(notForNumbers);
    } else if (index < 0) {
        out.append("None");
    } else {
        out.append("R3 + R1 + ", hotkeyButtons[index].label);
    }
}

void showsWheel(TextWriter &out) {
    if (!isAtOnce) {
        out.append(notForNumbers);
        return;
    }
    out.append(wheelRows.find(added) ? "开" : "关", "，", wheelRows.size(), " / ", mostOnWheel, " 已使用");
}

Item items[4];
void openAddTo(const Page &page);
Page addToPage = {.title = title, .opened = openAddTo, .isWindow = true};

void openAddTo(const Page & /*page*/) {
    int32_t size = 0;
    isOnQuickAccess = quickAccessPaths().find(added) >= 0;
    isPinned = pinnedPaths().find(added) >= 0;
    if (isInMenu(quickAccessFeature)) {
        items[size++] = Toggle("Quick access", isOnQuickAccess)
                            .onChange([] {
                                changeList(quickAccessPaths(), isOnQuickAccess, "Quick access is full");
                                isOnQuickAccess = quickAccessPaths().find(added) >= 0;
                            })
                            .about("One page with your own rows, first in the main menu");
    }
    if (isInMenu(hotkeysFeature)) {
        const Item row = Info("Hotkey", showsHotkey).about("Buttons that use the row while the menu is closed");
        items[size++] = isAtOnce ? row.onConfirm([] { pickHotkeyFor(added, addedLabel); }) : row;
    }
    if (isInMenu(quickWheelFeature)) {
        const Item row = Info("Quick wheel", showsWheel).about("Puts the row on the wheel and lets you arrange it");
        items[size++] = isAtOnce ? row.onConfirm([] { arrangeWheel(added); }) : row;
    }
    if (isInMenu(pinsFeature)) {
        items[size++] = Toggle(pinLabel, isPinned)
                            .id("pin")
                            .onChange([] {
                                changeList(pinnedPaths(), isPinned, "There is no room for more pinned rows");
                                isPinned = pinnedPaths().find(added) >= 0;
                            })
                            .about("Shows the row first on its own page");
    }
    addToPage.items = {items, size};
}

} // namespace

uint32_t addRowButton() {
    const bool hasAny = isInMenu(quickAccessFeature) || isInMenu(hotkeysFeature) || isInMenu(quickWheelFeature) ||
                        isInMenu(pinsFeature);
    return hasAny ? buttons::triangle : 0;
}

bool canAddRow(const Navigation &navigation) {
    const Navigation::Level &level = navigation.top();
    const List<const Item> rows = level.page->items;
    if (!rows.contains(level.cursor)) {
        return false;
    }
    if (level.page == &quickAccessPage) {
        return static_cast<bool>(quickAccessPathOf(rows[level.cursor]));
    }
    return (level.isSteady || isSearchPage(*level.page)) && isKindToAdd(rows[level.cursor]);
}

void showAddTo(Navigation &navigation) {
    const Navigation::Level &level = navigation.top();
    const bool isOurs = level.page == &addToPage || level.page == &hotkeyPickPage;
    if (isOurs || !level.page->items.contains(level.cursor)) {
        return;
    }
    if (!canAddRow(navigation)) {
        showNotice(level.isSteady ? "This row only shows something" : "The rows here change, so they cannot be added");
        return;
    }
    {
        const ShownRows shown(navigation);
        added = navigation.selectedPath();
        const OpenedRow row = openAddedRow();
        if (!row) {
            /* One on quick access that the menu no longer has can still be taken off. */
            if (const int32_t place = quickAccessPaths().find(added); added && place >= 0) {
                quickAccessPaths().remove(place);
                navigation.reload();
                showNotice("The menu no longer has this row, so it is off quick access");
            } else {
                showNotice("This row cannot be added");
            }
            return;
        }
        isAtOnce = isUsedAtOnce(*row.item);
        TextWriter(addedLabel).append(row.item->label());
        TextWriter(title).append(zh("Add to: "), addedLabel);
        TextWriter pinOut(pinLabel);
        pinOut.append(zh("Pin to top of "));
        writeZh(pinOut, row.on.page->title);
    }
    navigation.show(addToPage);
}

void requestPage(const Page &page) {
    requestedPage = &page;
}

void requestBack() {
    isBackRequested = true;
}

void closePage() {
    requestBack();
}

void followRequests(Navigation &navigation) {
    const Page *const page = requestedPage;
    const bool goesBack = isBackRequested;
    requestedPage = nullptr;
    isBackRequested = false;
    if (!navigation.isOpen()) {
        return;
    }
    if (page) {
        navigation.show(*page);
    } else if (goesBack) {
        navigation.goBack();
    }
}

void resetShortcuts() {
    added = {};
    requestedPage = nullptr;
    isBackRequested = false;
    resetQuickAccess();
    resetUses();
}

} // namespace ol
