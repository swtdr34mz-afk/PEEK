/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (PEEK) */
/* PEEK's factory patches (its own sounds, made for it: not the Peak's), the Init Patch last */
#pragma once
#include "Params.h"

namespace pk
{
constexpr int NLEGACY = 32;   /* the old bank: kept for players who had it (Programs/Legacy) */
extern const Patch *const LEGACY;
/* the factory: the INIT PATCH and three SIGNATURE sounds to learn from (Oxford Pad (pad), Poly Brass (poly), Fat Mono Bass (bass)) - the rest is the player's to make */
constexpr int NFACTORY = 4;
extern const Patch *const FACTORY;
} // namespace pk
