/*
 * Copyright (c)2013-2021 ZeroTier, Inc.
 *
 * Use of this software is governed by the Business Source License included
 * in the LICENSE.TXT file in the project's root directory.
 *
 * Change Date: 2026-01-01
 *
 * On the date above, in accordance with the Business Source License, use
 * of this software will be governed by version 2.0 of the Apache License.
 */
/****/

#ifndef ZTS_TCP_CONNECTION_CONTEXT_HPP
#define ZTS_TCP_CONNECTION_CONTEXT_HPP

namespace ZeroTier {

// Phy can deliver an event without a live socket user context. Never dispatch
// TCP data or writable events against an absent TcpConnection; retire the socket
// so subsequent polls cannot deliver the same orphaned event again.
template <typename CloseSocket>
inline bool ensureTcpConnectionContext(void** uptr, CloseSocket closeSocket)
{
    if (uptr && *uptr) {
        return true;
    }
    closeSocket();
    return false;
}

} // namespace ZeroTier

#endif
