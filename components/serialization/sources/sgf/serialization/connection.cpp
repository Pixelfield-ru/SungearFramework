//
// Created by stuka on 01.11.2026.
//

module;
#include "sgf/core/utility/macroses.h"

module sgf.serialization;

import std;
import sgf.core;

sgf::core::Vector<std::byte*>& sgf::serialization::impl::connections(size_t type_hash) noexcept
{
    static core::UnorderedMap<size_t, core::Vector<std::byte*>> serializers;
    return serializers[type_hash];
}
