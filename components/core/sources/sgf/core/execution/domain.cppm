//
// Created by stuka on 17.10.2026.
//

export module sgf.core:execution.domain;

import std;

export namespace sgf::core
{
    enum class ExecutionDomain : std::uint8_t
    {
        /// Runs on the calling thread.
        kCurrent,
        /// Runs in any thread.
        kAny
    };
}
