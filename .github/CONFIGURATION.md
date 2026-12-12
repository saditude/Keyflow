# GitHub project configuration

| File | Role |
| --- | --- |
| [workflows/ci.yml](workflows/ci.yml) | Runs repository checks, Windows builds/eight suites, Linux/seven portable suites and Windows artifact packaging. It never publishes a release. |
| [workflows/release.yml](workflows/release.yml) | Manually builds an approved matching version tag and creates an unpublished draft with curated notes and three assets. |
| [ISSUE_TEMPLATE/bug_report.yml](ISSUE_TEMPLATE/bug_report.yml) | Collects build, environment and reproduction details for defects. |
| [ISSUE_TEMPLATE/feature_request.yml](ISSUE_TEMPLATE/feature_request.yml) | Collects the user problem and proposed behavior for enhancements. |
| [ISSUE_TEMPLATE/config.yml](ISSUE_TEMPLATE/config.yml) | Requires a structured issue template. |
| [pull_request_template.md](pull_request_template.md) | Prompts for the resulting change and relevant validation. |
| [dependabot.yml](dependabot.yml) | Proposes updates for pinned GitHub Actions. |
| [CONTRIBUTING.md](CONTRIBUTING.md) | Describes focused changes, source boundaries and validation expected in pull requests. |
| [CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md) | Defines participation standards and private concern reporting. |
| [SECURITY.md](SECURITY.md) | Explains supported versions, security boundaries and private vulnerability reporting. |

Checkout does not persist credentials. CI permissions are read-only; the release job alone receives contents-write permission for its draft. External actions are pinned to full commit SHAs.

Human review of version 1.0 is complete. Public distribution follows the maintainer's explicit decision and the steps in [MAINTAINER.md](../docs/MAINTAINER.md). Repeated text in GitHub's file list is commit history; [FILES.md](../docs/FILES.md) provides actual per-file explanations.
