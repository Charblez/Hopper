# ADR: Microsoft sign-in

- **Date:** 2027-01-01
- **Status:** Proposed
- **Scope:** new `src/account/`, `cmake/HopperAccount.cmake`, new dependency QtKeychain

## Context

Online servers only accept players with a token from Microsoft, Xbox Live and Minecraft. Apps need their own Microsoft application ID, and Mojang approves each one before Minecraft's sign-in accepts it.

## Decision

- **Device code flow:** Hopper shows a code, and the user enters it on Microsoft's page in their own browser. Hopper never sees a password and needs no web view or secret.
- **Application ID:** set with `-DHOPPER_MICROSOFT_CLIENT_ID=<id>`. Without one, sign-in says it isn't set up. The ID isn't secret, so once Hopper has one it can become the default in `cmake/HopperAccount.cmake`.
- **Storage:** only the refresh token is kept, in the operating system's credential store through QtKeychain 0.18.0 (BSD-3-Clause, pinned by commit, static). If the store isn't available, the sign-in lasts until Hopper closes. It is never written to a file. `account.json` holds the player's name and id.
- **Ownership** is checked at every sign-in. Someone who signed in before can play without a connection. There are no offline accounts.
- **Test player:** debug builds also offer a player without an account, for servers with `online-mode=false`. The code is left out of release builds.

## Consequences & Risks

- Online play depends on Mojang's approval. Until then, sign-in ends with a message that says so.
- Configuring now downloads QtKeychain from GitHub.
- On GNOME the store needs libsecret. Linux builds without `libsecret-1-dev` warn and can't save a sign-in there. The release workflow installs it.
- Error 2148916262 is poorly documented, so its message is general.

## Verification

`clientTests` runs every step and refusal against a local server and checks that no token reaches the log or a file. The keychain was tried with gnome-keyring. Windows, macOS, KWallet and the real services need a hand test.
