/*
 * WireGuard implementation for ESP32 Arduino by Kenta Ida (fuga@fugafuga.org)
 * SPDX-License-Identifier: BSD-3-Clause
 */
#pragma once
#include <IPAddress.h>

class WireGuard
{
private:
    bool _is_initialized = false;
public:
    bool begin(const IPAddress& localIP, const char* privateKey, const char* remotePeerAddress, const char* remotePeerPublicKey, uint16_t remotePeerPort, uint16_t keepAliveSeconds = 0);  // patched: 0 = library default (10 s)
    void end();
    // patched: true while the peer has a valid session key, that is, the handshake worked and has not expired.
    bool peer_up() const;
    bool is_initialized() const { return this->_is_initialized; }
};
