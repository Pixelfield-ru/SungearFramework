//
// Created by stuka on 04.12.2026.
//

#pragma once

// The call is expanded in the including translation unit, which must import sgf.core.
#ifndef NDEBUG
#define SGF_ASSERT(expr, msg) \
    sgf::core::impl::assert_(#expr, expr, __FILE__, __LINE__, msg)
#else
#define SGF_ASSERT(expr, msg) ((void)0)
#endif
