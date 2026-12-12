# Security policy

## Supported versions

During private 1.0 review, security fixes target the default branch. After publication, they target current source and the most recent release. Older binaries may require an upgrade. This policy does not promise a response or fix deadline.

## Reporting an issue

If this repository offers **Security → Report a vulnerability**, use that private reporting flow. Repository maintainers must enable private vulnerability reporting before it is available.

If it is unavailable, contact a maintainer using a private method listed on their GitHub profile. If none is listed, open a public issue asking for a private reporting channel without including the vulnerability details. Do not post a working exploit, private profile data, or credentials in a public issue.

Include the affected version, operating system, a minimal reproduction, the impact, and any suggested mitigation. Ordinary hotkey conflicts or a game rejecting synthetic input belong in a normal bug report unless there is a distinct security impact.

## Application boundaries

Keyflow sends keyboard input to the focused application and mouse input to the selected cursor/fixed-point or macro target. Imported profiles can define key combinations with effects in that application, so review their rules before starting playback. Importing a profile does not start it.

Profile files contain configuration, not executable scripts. The application has no network service or update downloader. The Windows executable requests normal user privileges; a user can choose to elevate it when a target requires the same privilege level.

Distributed binaries are currently unsigned. Release SHA-256 checksums help compare downloads with the assets a maintainer published; they do not establish publisher identity or replace code signing.
