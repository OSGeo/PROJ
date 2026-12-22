/******************************************************************************
 *
 * Project:  PROJ
 * Purpose:  RAII guard to restore transient error handling state of a
 *           PJ_CONTEXT, even when an exception is thrown.
 *
 ******************************************************************************
 * Copyright (c) 2026, Deri Haerudi <Abcderyscreenprinting@gmail.com>
 *
 * Permission is hereby granted, free of charge, to any person obtaining a
 * copy of this software and associated documentation files (the "Software"),
 * to deal in the Software without restriction, including without limitation
 * the rights to use, copy, modify, merge, publish, distribute, sublicense,
 * and/or sell copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included
 * in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
 * OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
 * THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 ****************************************************************************/

#ifndef CONTEXT_STATE_GUARD_HPP_INCLUDED
#define CONTEXT_STATE_GUARD_HPP_INCLUDED

#include "proj.h"
#include "proj_internal.h"

NS_PROJ_START

namespace internal {

/** RAII guard that saves the transient error handling state of a PJ_CONTEXT
 * (error handler callback, its opaque application data, and the log level)
 * when it is constructed, and restores it when it goes out of scope.
 *
 * Several code paths of the library install a temporary error handler, or
 * temporarily lower the log level, around a call to another function. Since
 * that call may throw a C++ exception, the restoration must not be done by
 * hand at the end of the sequence: if the sequence is interrupted, the context
 * would keep a pointer to an object with automatic storage duration that is
 * about to be destroyed, and the next message logged on that context would be
 * written through that dangling pointer (stack-use-after-return).
 *
 * The caller constructs the guard in the innermost scope that contains the
 * call, then changes the state of the context as needed. The previous state
 * is restored when leaving that scope, normally or by stack unwinding. The
 * context must outlive the guard.
 */
class ContextStateGuard {
  public:
    explicit ContextStateGuard(PJ_CONTEXT *ctx) noexcept
        : m_ctx(ctx), m_logger(ctx->logger),
          m_loggerAppData(ctx->logger_app_data), m_logLevel(ctx->debug_level) {}

    ~ContextStateGuard() {
        m_ctx->logger = m_logger;
        m_ctx->logger_app_data = m_loggerAppData;
        m_ctx->debug_level = m_logLevel;
    }

    ContextStateGuard(const ContextStateGuard &) = delete;
    ContextStateGuard &operator=(const ContextStateGuard &) = delete;

  private:
    PJ_CONTEXT *m_ctx;
    void (*m_logger)(void *, int, const char *);
    void *m_loggerAppData;
    int m_logLevel;
};

} // namespace internal

NS_PROJ_END

#endif // CONTEXT_STATE_GUARD_HPP_INCLUDED
