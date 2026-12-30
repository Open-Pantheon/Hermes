# Building

Hermes builds for Linux. The native mcpp build uses C++26 for the host and
was verified on Linux x86-64 with GCC 16.2.1.

## Build locally

Clone the repository and its submodules. The submodules provide pinned codec
archives, protocol definitions, and GoogleTest.

```bash
git clone --recurse-submodules https://github.com/Open-Pantheon/Hermes.git
cd Hermes
```

Prepare the [local toolchain and development inputs](modularization/mcpp-migration.md)
for your distribution. For the Web UI, use the Bun version in `src_assets/common/assets/web/package.json` and install the locked frontend dependencies
in the checkout before building.

```bash
bun install --cwd src_assets/common/assets/web --frozen-lockfile
bun run --cwd src_assets/common/assets/web typecheck
MCPP_HOME="$PWD/.mcpp/local-home" MCPP_TOOLCHAIN="path:$PWD/.toolchain" \
  mcpp build --offline --release -p hermes-host --features web-assets
```

Wayland, X11, DRM, and VA-API are part of the default Linux host build. The
migration guide lists the optional KWin, Qt tray, XTest, PyroWave, and CUDA
features and shows how to build the session and card brokers separately.

### CUDA

Enable `cuda` for NVFBC capture. The release build uses CUDA 12.9.1 with
GCC 14 for the CUDA translation unit in C++20, the newest dialect supported
by the pinned nvcc. A separate host compiler builds the rest of Hermes. See the [local CUDA setup](modularization/mcpp-migration.md#build-and-check)
for the project-local toolkit and compiler paths.

## Rust interop

To develop or test a Rust component alongside Hermes's C++26 modules,
follow the [mcpp interop instructions](modularization/mcpp-migration.md#build-and-test-rust-components).
The [Rust workspace guide](../rust/README.md) covers Cargo, code checks, and
browser-targeted WebAssembly.

### Experimental Hestia WebTransport

The Linux host's optional `webtransport` feature links the Hestia Rust adapter.
The Arch, Ubuntu and Fedora packages include it. The listener stays off until
it is switched on.

`scripts/build-hestia-webtransport.sh` fetches the pinned Hestia commit and
builds the static library with the
[WebSocket fallback](configuration.md#hestia_browser_websocket_url). It needs
Git, jq, a C compiler and Rust 1.95 or later. Call it with `--fetch` first to
download the sources and crates for a later build without network access.

Use the local toolchain from the standard build.

~~~bash
scripts/build-hestia-webtransport.sh
adapter="$PWD/target/hestia-webtransport/install"
MCPP_HOME="$PWD/.mcpp/local-home" MCPP_TOOLCHAIN="path:$PWD/.toolchain" \
  HERMES_MCPP_WEBTRANSPORT_ARCHIVE="$adapter/lib/libhestia_webtransport.a" \
  HERMES_MCPP_WEBTRANSPORT_HEADERS="$adapter/include" \
  mcpp build --offline --release -p hermes-host --features web-assets,webtransport
~~~

The license texts of the linked Rust crates are in
`share/licenses/hestia-webtransport` below the same directory. Package staging
copies them to `/usr/share/licenses/hermes/hestia-webtransport`.

The Arch CI test job links a host with this adapter when transport source or
build inputs change. It checks paired status and live media with the test
programs from the same Hestia commit.

Set [hestia_webtransport_port](configuration.md#hestia_webtransport_port)
to enable the listener at runtime. The host advertises the port over paired
HTTPS after binding UDP successfully.

A paired client can opt in to the experimental media mirror by adding
`hestiaWebTransportMedia=1` to its authenticated launch or resume request.
After the normal permission and launch checks, Hermes may return
`hestiaWebTransportPort` and `hestiaWebTransportTicket`. The launch owner can
claim the one-time ticket over WebTransport before starting RTSP. The RTSP
session still sends GameStream audio and video. A failed offer or closed
WebTransport source leaves the GameStream launch available.

`hestiaWebTransportPause` in the same reply is the longest time in milliseconds
between two pictures of a still screen. It also tells the client that it may
pause the GameStream copy while WebTransport plays. The client sends the
encrypted control message `0x5508` with one byte: bit 0 pauses video and bit 1
audio. A cleared bit resumes the track, video with a new keyframe. GameStream
also resumes by itself when the client closes WebTransport, or stops answering
for about two seconds.

A ticket works once. To return to WebTransport later in the same stream, the
client sends the empty encrypted control message `0x5509`. Hermes checks the
pairing, permission and route again and answers with `0x550A`: the port (16 bits),
the value of `hestiaWebTransportPause` (32 bits), both little-endian, and the 16
bytes of a new ticket. The previous ticket stops working and GameStream resumes.
Hermes gives a stream at most one ticket every two seconds and does not answer a
request that it refuses.

## Packages

The [Linux package staging instructions](modularization/mcpp-migration.md#stage-a-fedora-package-payload)
show how to build the host, brokers, and companion tools with their installed
asset and library paths. Package CI jobs specify distribution-specific
dependencies and artifact assembly. See the [build workflow](https://github.com/Open-Pantheon/Hermes/blob/main/.github/workflows/build.yml).
