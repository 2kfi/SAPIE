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

#ifndef ISTEAMBILLING002_H
#define ISTEAMBILLING002_H
#ifdef STEAM_WIN32
#pragma once
#endif

#include "steam_api_common.h"

// 43 slots (0-42) per tools/skynet/specs/SteamBilling002.txt: every slot is
// named _unknown_fn_N with argc 0 in the spec. Return types below follow the
// spec per slot (bool / int / const char *), they are NOT all bool.
// Argument types beyond arity 0 are unknown; see steam_billing.h.
class ISteamBilling002
{
public:
	virtual bool _unknown_fn_1() = 0;
	virtual bool _unknown_fn_2() = 0;
	virtual bool _unknown_fn_3() = 0;
	virtual bool _unknown_fn_4() = 0;
	virtual bool _unknown_fn_5() = 0;
	virtual bool _unknown_fn_6() = 0;
	virtual bool _unknown_fn_7() = 0;
	virtual bool _unknown_fn_8() = 0;
	virtual bool _unknown_fn_9() = 0;
	virtual bool _unknown_fn_10() = 0;
	virtual bool _unknown_fn_11() = 0;
	virtual bool _unknown_fn_12() = 0;
	virtual bool _unknown_fn_13() = 0;
	virtual bool _unknown_fn_14() = 0;
	virtual bool _unknown_fn_15() = 0;
	virtual bool _unknown_fn_16() = 0;
	virtual bool _unknown_fn_17() = 0;
	virtual bool _unknown_fn_18() = 0;
	virtual bool _unknown_fn_19() = 0;
	virtual int _unknown_fn_20() = 0;
	virtual int _unknown_fn_21() = 0;
	virtual int _unknown_fn_22() = 0;
	virtual int _unknown_fn_23() = 0;
	virtual int _unknown_fn_24() = 0;
	virtual int _unknown_fn_25() = 0;
	virtual int _unknown_fn_26() = 0;
	virtual const char *_unknown_fn_27() = 0;
	virtual int _unknown_fn_28() = 0;
	virtual int _unknown_fn_29() = 0;
	virtual int _unknown_fn_30() = 0;
	virtual int _unknown_fn_31() = 0;
	virtual int _unknown_fn_32() = 0;
	virtual int _unknown_fn_33() = 0;
	virtual int _unknown_fn_34() = 0;
	virtual int _unknown_fn_35() = 0;
	virtual int _unknown_fn_36() = 0;
	virtual int _unknown_fn_37() = 0;
	virtual const char *_unknown_fn_38() = 0;
	virtual int _unknown_fn_39() = 0;
	virtual int _unknown_fn_40() = 0;
	virtual bool _unknown_fn_41() = 0;
	virtual bool _unknown_fn_42() = 0;
	virtual bool _unknown_fn_43() = 0;
};

#define STEAMBILLING_INTERFACE_VERSION "SteamBilling002"

#endif // ISTEAMBILLING002_H
