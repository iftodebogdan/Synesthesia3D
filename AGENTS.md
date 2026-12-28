# Instructions for AI agents

Synesthesia3D: a thin graphics layer over Direct3D 9 (C++, Windows DLL), with two asset tools. [SynesthesiaFramework](https://github.com/iftodebogdan/SynesthesiaFramework) contains it as a git submodule, and the demo application [GITechDemo](https://github.com/iftodebogdan/GITechDemo) (the "client") is built on that framework.

## Start here

1. Read [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) before reading sources: sections 1 to 3, then those your task touches.
2. For why things are the way they are, see the [work journal](docs/ai/journal/README.md).

## Keep the records current

- **Update `docs/ARCHITECTURE.md` in the same change** whenever files, structure, public API, build settings, file formats or behaviour change. If it disagrees with the code, the code wins: fix the document.
- Known defects are in [docs/KNOWN_ISSUES.md](docs/KNOWN_ISSUES.md). Delete an entry when you fix it; add defects you find and do not fix.
- Journal entries are the **exception**, not the norm: add one (template in `docs/ai/journal/README.md`) only for a large or complex task. Not for builds, checks, commits or small fixes.
- This repository is public. No user names, email addresses or machine-specific paths in documents.

## Conventions

- Folder names are lowercase. No `S3D` prefix on file names.
- Public headers in `include/Synesthesia3D/`, private ones in `src/`. Vendored code in `external/`; do not restyle it.
- A new source file goes into the project **and** its `.filters` file (the list of the DLL is `Synesthesia3D.vcxitems`).
- Headers start with `#pragma once`.
- Keep CRLF line endings and UTF-8 BOMs. Git Bash `sed -i` strips CRLF: check after scripted edits.
- Warnings are errors.

## Build and verify

```text
MSBuild.exe Synesthesia3DTools.sln -m -p:Configuration=<Debug|Release> -p:Platform=<Windows_x64|Windows_x86>
```

- A change to project files, headers or folders needs a build on both platforms of `Debug` and `Release` here, and of all three configurations of the client. The `Profile` configuration is only built there.
- There are no automated tests. A change in behaviour is verified by running the client.

## Git

- No commits or pushes unless asked. No AI attribution in commit messages or pull request descriptions (no `Co-Authored-By` or "generated with" lines): the journal records what agents did.
- `main` only takes pull requests that GitHub has built successfully (`.github/workflows/build.yml`). Create them with the label `merge` (`gh pr create --label merge`): once the build has passed, `.github/workflows/merge.yml` moves `main` forward to the pull request's last commit, unchanged.
- Do not use GitHub's merge button: it creates new commits, and a pin in another repository would then point at one that is not on `main`. Only pull requests from forks need it, because the job leaves those alone.
- If `main` has moved on in the meantime, that job fails. Rebase the branch, push it with `--force-with-lease`, and move the pins that point to its old commits. `main` takes no merge commits.
- Never rewrite published history: the framework pins commits of this repository, and they must not disappear.
