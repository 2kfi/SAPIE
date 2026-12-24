#pragma once
/* Copyright (C) 2019 Mr Goldberg
   This file is part of the Goldberg Emulator

   The Goldberg Emulator is free software; you can redistribute it and/or
   modify it under the terms of the GNU Lesser General Public
   License as published by the Free Software Foundation; either
   version 3 of the License, or (at your option) any later version.

   The Goldberg Emulator is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
   Lesser General Public License for more details.

   You should have received a copy of the GNU Lesser General Public
   License along with the Goldberg Emulator; if not, see
   <http://www.gnu.org/licenses/>.  */

#ifndef STEAM_BILLING_H
#define STEAM_BILLING_H

#include "base.h"
#include "../sdk_includes/isteambilling002.h"

// Stub for SteamBilling002: 43 slots (0-42, _unknown_fn_1.._unknown_fn_43)
// per tools/skynet/specs/SteamBilling002.txt. NOTE: spec signatures beyond
// return type and arity are unknown -- every slot lists argc 0 and empty
// args, so all methods here take no arguments. Return types follow the spec
// per slot (bool x22, int x19, const char * x2); spec is NOT all-bool.
// Extra caller-pushed args are harmless for a callee that ignores them.
// Safe defaults: false / 0 / "" per return type. Dispatch wiring is done
// by the parent session.
class Steam_Billing : public ISteamBilling002
{
    class Settings *settings;
    class Networking *network;
    class SteamCallResults *callback_results;
    class SteamCallBacks *callbacks;
public:
    Steam_Billing()
    {
        this->settings = nullptr;
        this->network = nullptr;
        this->callback_results = nullptr;
        this->callbacks = nullptr;
    }

    Steam_Billing(class Settings *settings, class Networking *network, class SteamCallResults *callback_results, class SteamCallBacks *callbacks)
    {
        this->settings = settings;
        this->network = network;
        this->callback_results = callback_results;
        this->callbacks = callbacks;
    }

    bool _unknown_fn_1() { PRINT_DEBUG("%s\n", __FUNCTION__); return false; }
    bool _unknown_fn_2() { PRINT_DEBUG("%s\n", __FUNCTION__); return false; }
    bool _unknown_fn_3() { PRINT_DEBUG("%s\n", __FUNCTION__); return false; }
    bool _unknown_fn_4() { PRINT_DEBUG("%s\n", __FUNCTION__); return false; }
    bool _unknown_fn_5() { PRINT_DEBUG("%s\n", __FUNCTION__); return false; }
    bool _unknown_fn_6() { PRINT_DEBUG("%s\n", __FUNCTION__); return false; }
    bool _unknown_fn_7() { PRINT_DEBUG("%s\n", __FUNCTION__); return false; }
    bool _unknown_fn_8() { PRINT_DEBUG("%s\n", __FUNCTION__); return false; }
    bool _unknown_fn_9() { PRINT_DEBUG("%s\n", __FUNCTION__); return false; }
    bool _unknown_fn_10() { PRINT_DEBUG("%s\n", __FUNCTION__); return false; }
    bool _unknown_fn_11() { PRINT_DEBUG("%s\n", __FUNCTION__); return false; }
    bool _unknown_fn_12() { PRINT_DEBUG("%s\n", __FUNCTION__); return false; }
    bool _unknown_fn_13() { PRINT_DEBUG("%s\n", __FUNCTION__); return false; }
    bool _unknown_fn_14() { PRINT_DEBUG("%s\n", __FUNCTION__); return false; }
    bool _unknown_fn_15() { PRINT_DEBUG("%s\n", __FUNCTION__); return false; }
    bool _unknown_fn_16() { PRINT_DEBUG("%s\n", __FUNCTION__); return false; }
    bool _unknown_fn_17() { PRINT_DEBUG("%s\n", __FUNCTION__); return false; }
    bool _unknown_fn_18() { PRINT_DEBUG("%s\n", __FUNCTION__); return false; }
    bool _unknown_fn_19() { PRINT_DEBUG("%s\n", __FUNCTION__); return false; }
    int _unknown_fn_20() { PRINT_DEBUG("%s\n", __FUNCTION__); return 0; }
    int _unknown_fn_21() { PRINT_DEBUG("%s\n", __FUNCTION__); return 0; }
    int _unknown_fn_22() { PRINT_DEBUG("%s\n", __FUNCTION__); return 0; }
    int _unknown_fn_23() { PRINT_DEBUG("%s\n", __FUNCTION__); return 0; }
    int _unknown_fn_24() { PRINT_DEBUG("%s\n", __FUNCTION__); return 0; }
    int _unknown_fn_25() { PRINT_DEBUG("%s\n", __FUNCTION__); return 0; }
    int _unknown_fn_26() { PRINT_DEBUG("%s\n", __FUNCTION__); return 0; }
    const char *_unknown_fn_27() { PRINT_DEBUG("%s\n", __FUNCTION__); return ""; }
    int _unknown_fn_28() { PRINT_DEBUG("%s\n", __FUNCTION__); return 0; }
    int _unknown_fn_29() { PRINT_DEBUG("%s\n", __FUNCTION__); return 0; }
    int _unknown_fn_30() { PRINT_DEBUG("%s\n", __FUNCTION__); return 0; }
    int _unknown_fn_31() { PRINT_DEBUG("%s\n", __FUNCTION__); return 0; }
    int _unknown_fn_32() { PRINT_DEBUG("%s\n", __FUNCTION__); return 0; }
    int _unknown_fn_33() { PRINT_DEBUG("%s\n", __FUNCTION__); return 0; }
    int _unknown_fn_34() { PRINT_DEBUG("%s\n", __FUNCTION__); return 0; }
    int _unknown_fn_35() { PRINT_DEBUG("%s\n", __FUNCTION__); return 0; }
    int _unknown_fn_36() { PRINT_DEBUG("%s\n", __FUNCTION__); return 0; }
    int _unknown_fn_37() { PRINT_DEBUG("%s\n", __FUNCTION__); return 0; }
    const char *_unknown_fn_38() { PRINT_DEBUG("%s\n", __FUNCTION__); return ""; }
    int _unknown_fn_39() { PRINT_DEBUG("%s\n", __FUNCTION__); return 0; }
    int _unknown_fn_40() { PRINT_DEBUG("%s\n", __FUNCTION__); return 0; }
    bool _unknown_fn_41() { PRINT_DEBUG("%s\n", __FUNCTION__); return false; }
    bool _unknown_fn_42() { PRINT_DEBUG("%s\n", __FUNCTION__); return false; }
    bool _unknown_fn_43() { PRINT_DEBUG("%s\n", __FUNCTION__); return false; }
};

#endif // STEAM_BILLING_H
