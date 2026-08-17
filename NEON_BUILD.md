# Neon Browser build

Neon Browser is based on Firefox ESR 153 and retains the Mozilla Public License 2.0 notices required by upstream.

## macOS Apple Silicon

```sh
export MOZCONFIG=.mozconfig-neon
./mach bootstrap --application-choice=browser
./mach build
./mach package
```

The unsigned DMG is written below `obj-neon/dist/`. On a machine without an Apple Developer ID, open it with Finder's **Open** context action. The application is not notarized.

## Windows x64

Run the same commands in MozillaBuild, followed by `./mach package` and `./mach installer`. The unsigned installer is created below `obj-neon/dist/install/sea/` and may trigger SmartScreen.

## Network behavior

- `neon://` is a standard, trustworthy Gecko protocol.
- The underlying HTTPS channel targets the configured Neon edge while the visible URI and principal remain in the Neon namespace.
- Edge responses must carry a valid Ed25519 signature matching the key embedded in `NeonResponseVerifier.sys.mjs`.
- Public-web subresources requested by a Neon principal are rejected in `nsIOService`.
- The address bar accepts `neon://`, internal `about:` pages and known Neon suffixes; all other destinations return to `domains.neon`.
