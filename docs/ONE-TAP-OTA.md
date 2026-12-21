# One-tap updates

For local testing, install the signed-upload bootstrap once using the existing
BOOT-and-code updater. After that, choose a signed `.oomi` package on **Update**.
Oomi does not need internet access, a release feed, or an account for this path.
Custom firmware still uses the existing physical confirmation flow.

Enable the offline path with `OOMI_LOCAL_SIGNED_UPDATE`, a positive
`OOMI_RELEASE_VERSION`, and the P-256 public key in the local configuration.
The signing utility emits an `.oomi` file alongside the optional HTTPS feed
files. Keep the private key outside version control and never upload it.
Use a package with a release counter higher than the installed build.

## What the user sees

Open **Update**: the page checks the official feed and offers **Install update**
when a verified newer release is available. Oomi downloads it directly and
reports the result. There is no update code, file picker, app, or account.

## Trust and release inputs

- Oomi checks a fixed HTTPS release feed with a trusted CA. The browser sends
  neither an image nor a URL to the official installer.
- The device verifies a signed manifest using an embedded release public key.
  The signed data binds the hardware target, release counter, application
  length, SHA-256 digest, and download path. The private key stays off the
  device and out of the repository.
- Reject an unknown target, an older or equal release, an invalid signature,
  or an image too large for the inactive app slot before offering installation.
  Installation is a deliberate same-origin POST, not a GET or background job.
- Stream the application to the inactive slot. Do not select it for boot
  until its exact length and SHA-256 match the verified manifest.
- Verify rollback support on the **installed bootloader**, not just the
  build configuration. Confirm the new app only after startup checks; test
  failure recovery on a spare board before turning on code-free OTA.
- Do not resize partitions or rewrite the history filesystem in either OTA
  path. Keep USB recovery available.

To enable this feature, copy `include/oomi_release_config.example.h` to
`include/oomi_release_config.h`. Configure a direct HTTPS release directory
that serves files with Content-Length and no redirects, its CA certificate,
the P-256 signing public key, and the installed release counter. Rebuild for
each release with its new counter and pass that same counter to the signing tool.
Publish the application and signature before the manifest. A mismatch fails closed.
An unconfigured build keeps the code-based updater as its only live path.

### Local pull test (no file picker after setup)

Serve the signed release directory on a Mac on the same LAN using
`tools/serve_local_releases.py`. Bind it to the Mac's LAN address, use a TLS
certificate for that address, and configure Oomi to trust that certificate.
Keep the TLS key and the release-signing key outside the served directory.
Install the feed-configured bootstrap once via signed upload, then open
**Update** and tap **Install update**. Oomi, not the phone, downloads the app.
The test server must stay running and the Mac must keep the configured IP.

Acceptance on hardware: install a newer signed image, confirm the dashboard
returns and history survives, then try a corrupt signature, truncated image,
older counter, and a signed test image that fails its startup check. The last
test is what proves the installed bootloader rolls back; a successful compile
does not. Startup confirmation currently requires Wi-Fi and the local web
server to come up within 90 seconds.

The local staging tool signs the exact manifest bytes, without publishing
anything or copying the private key:

```sh
python3 tools/sign_release.py firmware.bin 1 --key /path/to/private.pem --output /path/to/new-stage
```
