//
// Created by stuka on 14.10.2026.
//

export module sgf.core:utility.assert;

import std;


export namespace sgf::core::impl
{
    void assert_(const char* expr, bool expr_eval, const char* file, int line, const char* msg);
}
