//
// Created by stuka on 02.11.2026.
//

#pragma once

#include "macroses.h"

#define SGF_DEFER(func) sgf::core::Defer SGF_CONCAT(defer_, __LINE__)(func)
