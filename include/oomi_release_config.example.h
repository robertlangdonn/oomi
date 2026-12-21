#pragma once

// Copy to oomi_release_config.h to enable official releases.
// Use a direct HTTPS directory, without a trailing slash or redirects.
#define OOMI_RELEASE_FEED "https://releases.example.invalid/oomi"
#define OOMI_RELEASE_VERSION 1

// Replace with the feed's CA certificate and the P-256 release PUBLIC key.
// Never place the private key in firmware.
// For offline uploads, omit OOMI_RELEASE_FEED and define OOMI_LOCAL_SIGNED_UPDATE.
constexpr char kOomiReleaseCa[] = "replace with PEM CA certificate";
constexpr char kOomiReleasePublicKey[] = "replace with PEM public key";
