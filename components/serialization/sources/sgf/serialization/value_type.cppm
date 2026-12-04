//
// Created by stuka on 02.11.2026.
//

export module sgf.serialization:value_type;

import std;

export namespace sgf::serialization
{
    enum class ValueType : std::int8_t
    {
        kDirect,
        kObject,
        kArray
    };
}
