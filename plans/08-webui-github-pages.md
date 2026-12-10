# Deploy the Web UI to GitHub Pages

## Outcome

Publish `tools/webui/` as the repository's GitHub Pages site whenever its
contents change on `main`. Keep `make webui` available for local development.
The expected URL, unless the repository has a custom Pages domain, is
<https://x1unix.github.io/vfd-clock-esp32/>.

## Findings

- `tools/webui/index.html` contains all HTML, CSS, and JavaScript inline. There
  is no package manager, bundler, or build step to run.
- There are no existing `.github` workflows in this checkout, and
  `origin/HEAD` points to `main`.
- The UI uses Web Bluetooth. Hosting over HTTPS supplies the secure origin;
  browser support and access to a nearby clock are still required.

## Implementation

1. Add `.github/workflows/deploy-webui.yml` with these triggers:
   - Pushes to `main` that change `tools/webui/**` or the workflow itself.
   - `workflow_dispatch` for initial publication and manual redeployment.
   - No deployment on pull requests or feature-branch pushes. Guard the job
     with `github.ref == 'refs/heads/main'` so a manual run on another branch
     cannot publish it either.
2. Use a single `ubuntu-latest` deployment job, since there is no build step:
   - Pin every action's `uses:` reference to its verified full 40-character
     commit SHA, including checkout and all Pages actions. Resolve the release
     versions below to commits during implementation and retain the version
     as an inline comment; do not use mutable tags in `uses:` references.
   - Check out the triggering revision with `actions/checkout@v6`.
   - Configure Pages with `actions/configure-pages@v5`.
   - Upload only `tools/webui` with `actions/upload-pages-artifact@v4`, placing
     its `index.html` at the site root.
   - Publish with `actions/deploy-pages@v4`, assigning step ID `deployment`.
   - Set permissions to `contents: read`, `pages: write`, and `id-token: write`.
     Use the built-in `GITHUB_TOKEN`; no personal token is needed.
   - Use the `github-pages` environment and set its URL to
     `${{ steps.deployment.outputs.page_url }}`.
   - Use a shared `pages` concurrency group with `cancel-in-progress: false`
     to serialize deployments without interrupting one in progress.
3. Update the README's Web UI section with the hosted URL, the automatic
   deployment triggers, manual deployment instructions, and the existing local
   development command. Mention that connecting requires a browser with Web
   Bluetooth support and a nearby clock.
4. Document the one-time repository setup: select **Settings → Pages → Build
   and deployment → Source → GitHub Actions**. Confirm the `github-pages`
   environment permits deployments from `main`. After merging the workflow,
   run it manually on `main` for the initial deployment. Repository settings
   and the deployed URL will be verified during rollout; they have not been
   inspected as part of this plan.

## Verification

- Validate workflow YAML and run `actionlint` if available. Check the event
  filters, branch guard, permissions, artifact directory, and environment URL.
- Verify every action reference uses a full commit SHA matching the intended
  upstream release, with its release version recorded in a comment.
- Confirm the artifact's root is `tools/webui` and contains `index.html`;
  firmware, documentation, and other repository files must not be published.
- Run `make build` as the repository-required regression check during
  implementation. Source formatting is only needed if source files change.
- After merge and Pages setup, manually deploy `main` and verify the workflow
  succeeds and reports the deployed environment URL.
- Open that HTTPS URL and confirm the UI renders without JavaScript errors.
  With a supported browser and clock, verify connection, time sync,
  environmental readings, and notification sending.
- On subsequent changes, confirm a push affecting `tools/webui/**` deploys;
  a firmware-only push does not. Confirm pull requests and manual runs on
  other branches cannot publish.

## Reference

[GitHub Pages custom workflow documentation](https://docs.github.com/en/pages/getting-started-with-github-pages/using-custom-workflows-with-github-pages)
describes the static-site deployment actions, token permissions, and deployment
environment used above.
