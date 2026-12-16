# Mesh fork (`mesh-hooks`)

This branch is a shared patch series for the Android userspace relays in
[OpenCode Mobile](https://github.com/chliny/opencode-mobile-mesh) and
[DSH Mobile Mesh](https://github.com/sorsama/deepseek-harness-mobile). Both apps
embed libzt and expose it to the host app through an app-local TCP relay, so the
transport fixes below are not application-specific.

Base: upstream `a707ea6`. Branch: `mesh-hooks`. The nested
`ext/ZeroTierOne` submodule points at
[`chliny/ZeroTierOne@mesh-hooks`](https://github.com/chliny/ZeroTierOne/tree/mesh-hooks),
which is upstream `dev` plus the local `resetPeerPaths` patch; `ext/lwip` and
`ext/lwip-contrib` stay upstream.

## What the branch adds

**Core (via the ZeroTierOne fork)**

- `Node::resetPeerPaths()` → `zts_core_reset_paths()`. After a Wi-Fi/cellular
  handover the node keeps preferring the direct paths it learned on the retired
  underlay and black-holes traffic on them for minutes. This applies the reset
  the core itself performs on an external-address change: one ECHO per cached
  path, and the path is not used again until it answers. Root/planet paths are
  reset too because they were also learned on the retired underlay and a
  self-hosted planet can be the dialed host; a root left without paths
  immediately recontacts its stable endpoints.

**Connect**

- `zts_connect_begin()` / `zts_connect_with_token()` / `zts_connect_cancel()` /
  `zts_connect_end()` register a bounded dial under a token, so a retired attempt
  can be cancelled without touching a newer socket that reused the same lwIP
  descriptor.
- An explicit timeout now bounds the individual `lwip_connect` call (a blocking
  connect has taken 44s on Android despite a 5s budget), and polling is sliced at
  100ms so cancellation is honoured promptly.
- A successful blocking connect returns immediately instead of sleeping 250ms;
  `errno` is preserved across that decision.

**JNI and Java bindings**

- Socket reads/writes copy through a native buffer instead of pinning a Java
  array across a blocking libzt call, and failures use the calling thread's
  `errno` rather than the process-global `zts_errno` that another relay worker
  can overwrite.
- `ZTS_ERR_SERVICE` no longer degenerates to `0`, which Java read as EOF.
- `ZeroTierSocket` gains `connect(..., timeoutMs)`, `cancelConnect()`, and a
  `close()` that never frees a descriptor whose connect is still running.
- `ZeroTierInputStream` / `ZeroTierDatagramSocket` report lwIP `SO_RCVTIMEO` as
  `SocketTimeoutException` (errno 11) instead of treating `ECONNRESET` (104) as
  EINTR; `OutputStream` writes its whole buffer; `setSoTimeout()` converts
  milliseconds to the seconds/microseconds libzt expects.
- Adds `zts_bsd_setsockopt_int`, `zts_core_reset_paths` and
  `zts_peer_path_diagnostics` (aggregate counts only — no peer identity or
  physical address).

**Node service**

- `resetPeerPaths()` queues the core reset onto the service thread, where path
  mutation cannot race the receive path.
- `join`/`leave` and node teardown are serialized against node lifetime.
- A TCP upcall with no live connection context closes the socket instead of
  dispatching through a null `TcpConnection`.

## Consuming it

```sh
git submodule add -b mesh-hooks https://github.com/chliny/libzt.git third_party/libzt
git -C third_party/libzt submodule update --init --recursive
```

`ext/ZeroTierOne` is redirected by this branch's `.gitmodules`, so the recursive
update is enough. Pin the submodule to a commit, as usual; do not follow the
branch head implicitly.

## Change policy

- Keep this branch releasable: one topic per commit, buildable with CMake + NDK
  27 (`-DZTS_ENABLE_JAVA=ON` for the JNI bindings).
- Every behavioural change needs a test where the behaviour is host-testable
  (`test/`), otherwise a note in the commit message explaining how it was
  validated on a device.
- These patches are written to be upstreamable. If upstream accepts them, delete
  the corresponding commits here and re-point both consumers at upstream.
