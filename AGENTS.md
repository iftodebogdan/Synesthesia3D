# Instructions for AI agents

Synesthesia3D: a thin graphics layer over Direct3D 12, Direct3D 11, Vulkan and Direct3D 9 (C++, Windows, static library), with two asset tools. [SynesthesiaFramework](https://github.com/iftodebogdan/SynesthesiaFramework) contains it as a git submodule, and the demo application [GITechDemo](https://github.com/iftodebogdan/GITechDemo) (the "client") is built on that framework.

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
- New external libraries come from vcpkg (section 4 of the architecture document), not into the repository.
- The projects are generated from the `*.sharpmake.cs` files, which take every source file in their folders. Run `generate.bat` after adding, moving or deleting one. Never edit a generated project.
- Headers start with `#pragma once`.
- Keep CRLF line endings and UTF-8 BOMs. Git Bash `sed -i` strips CRLF: check after scripted edits.
- Warnings are errors.

## Build and verify

```text
generate.bat
MSBuild.exe Synesthesia3D.sln -m -p:Configuration=<Debug|Release>
MSBuild.exe build\projects\Synesthesia3D.vcxproj -m -p:Configuration=Profile -p:Platform=x64
```

- A change to the scripts, headers or folders needs all three configurations, here and in the client.
- Run the tests, `build\bin\<configuration>\Synesthesia3DTests.exe`, in Debug and Release. GitHub only runs those that need no graphics card.
- A fix or a new feature comes with a test that fails without it, if a test can show it.
- The tests do not cover everything (section 13 of the architecture document), so also run the client after a change in behaviour.

## Git

- No commits or pushes unless asked. No AI attribution in commit messages or pull request descriptions (no `Co-Authored-By` or "generated with" lines): the journal records what agents did.
- `main` only takes pull requests that GitHub has built successfully (`.github/workflows/build.yml`).
- The label `merge` means "merge this as soon as the build has passed" (`gh pr create --label merge`). `.github/workflows/merge.yml` then moves `main` forward to the pull request's last commit, unchanged, and starts a build of `main`. Without the label, a pull request is only built and stays open, for example because it is not finished. The label can be added later, and removing it in time stops the merge.
- Do not use GitHub's merge button or its auto-merge: they create new commits, and a pin in another repository would then point at one that is not on `main`. Only pull requests from forks need it, because the job leaves those alone.
- If `main` has moved on in the meantime, that job fails. Rebase the branch, push it with `--force-with-lease`, and move the pins that point to its old commits. `main` takes no merge commits.
- Never rewrite published history: the framework pins commits of this repository, and they must not disappear.
