#pragma once

#include "ol/ol.hpp"

/* Asks before a slot in the settings loses what is in it, as nothing brings that back. */
class SlotChanges {
  public:
    bool canSave(bool isEmpty, int32_t slot) {
        return isEmpty || saving_.confirms("再次按下即可更换该插槽中的内容。", slot);
    }

    bool canClear(bool isEmpty, int32_t slot) {
        if (isEmpty) {
            ol::showProblem("该插槽是空的。");
            return false;
        }
        return clearing_.confirms("再次按下可清除该插槽。", slot);
    }

  private:
    ol::SecondPress saving_;
    ol::SecondPress clearing_;
};
