# Maintainer guide

This guide is for maintainers of the `eclipse-score/baselibs` repository who publish module releases.
By following this guide, you can build, validate, document, and publish a `score_baselibs` release on GitHub.
It doesn't cover general development setup or code contributions; for those topics, see the [README](README.md).

## Release the baselibs module

A module release combines an automated GitHub Actions workflow with agent-assisted release note generation and a manual maintainer review.

### Before you begin

Before you start a release, confirm that you have the following prerequisites:

- Write permissions to the `eclipse-score/baselibs` repository on GitHub to trigger workflows and publish releases.
- A local clone of the repository with a coding agent configured to load `.agents/skills/release-notes-skill/SKILL.md`.
- An authenticated GitHub command-line interface (CLI) (`gh`) session in your local environment, which the release notes skill uses to read the draft release and pull request metadata.

### Publish a release

To create and publish a module release, complete the following steps:

1. Run the [Release workflow](https://github.com/eclipse-score/baselibs/actions/workflows/release.yml) in GitHub Actions with the target version tag, for example `v0.3.0`.
   The workflow runs the Linux and QNX builds, linters, and sanitizers.
   When all jobs succeed, the workflow creates a draft release on the [Releases](https://github.com/eclipse-score/baselibs/releases) page with an auto-generated `What's Changed` list.
2. After the workflow completes, invoke the release notes skill in your coding agent with the release tag:

   ```text
   /release-notes-skill RELEASE_TAG
   ```

   Replace `RELEASE_TAG` with the Git tag from step 1, for example `v0.3.0`.
   The agent reads the draft release and its pull requests, then outputs the complete release body with the `Notable Changes` section filled in.
3. On the [Releases](https://github.com/eclipse-score/baselibs/releases) page, click **Edit** on the draft release.
4. Paste the output from the release notes skill into the release description field, replacing the existing draft body.
5. Review the release draft to verify that the metadata, `Notable Changes` entries, `What's Changed` links, and attached coverage archive are accurate.
6. If the release passes review, select **Set as the latest release** and click **Publish release**.
   Automation in the [S-CORE Bazel Registry](https://github.com/eclipse-score/bazel_registry/) periodically checks for published releases and adds the `score_baselibs` version automatically, so no further action is required.
7. Optional: To add the release to the [S-CORE Bazel Registry](https://github.com/eclipse-score/bazel_registry/) immediately instead of waiting for the scheduled check, manually trigger the [Check for Module Updates workflow](https://github.com/eclipse-score/bazel_registry/actions/workflows/check_new_releases.yml) with `score_baselibs` in the `module` input field.

### Verify the release

To confirm that the release succeeded, open the [Releases](https://github.com/eclipse-score/baselibs/releases) page and verify that the release displays the **Latest** badge, the formatted release notes, and the coverage archive asset.
