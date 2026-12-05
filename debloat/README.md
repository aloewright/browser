# Debloated Brave for macOS

This customization of Brave Core's stable release removes Brave's optional
services at compile time and keeps Brave Shields and opt-in Sync. Build from
the fork's `release/stable` branch to use its current stable baseline.

## What is removed

The `is_brave_debloated` flag compiles out the same features as Brave Origin
by default.

- Brave Rewards, Brave Ads
- Brave Wallet
- Brave VPN
- Leo (AI chat) and local AI
- Brave News, Brave Talk
- Tor windows
- Playlist, Speedreader, Wayback Machine prompts
- Web Discovery, PSST, email aliases, Brave education pages
- Stats updater (the daily usage ping)

The same flag also disables the following services and changes search defaults.

- **Telemetry:** P3A (forced off, cannot be re-enabled), SERP metrics, referral
  and promo-code pings, crash-report uploads (no upload URL at all, so consent
  cannot turn them back on), webcompat report uploads. UMA was already off in
  Brave. The settings and onboarding toggles for these are hidden.
- **Griffin/variations:** no seed is fetched (`brave_variations_server_url`
  is empty). See the profile caveat below.
- **Auto-update:** Sparkle and Omaha 4 are not built, so the fork never
  updates itself into stock Brave. Release signing skips Sparkle.
- **Promos:** Brave Search conversion banners and the omnibox promo button,
  auto-opened What's New, the Japan welcome marketing tab, Brave Account
  sign-in, the Brave Origin purchase upsell, the welcome Web Discovery step.
- **Search suggestions** are opt-in in every region. Stock Brave turns them on
  by default in some countries, which sends every omnibox keystroke to the
  search engine.
- **"Report a broken site"** (app menu, macOS Help menu, Shields panel) is
  removed, since there is no report endpoint.

Stock behaviour is unchanged when `is_brave_debloated = false`.

## What is kept, and why

- **Brave Shields.** Ad and tracker blocking, fingerprinting and cookie
  protections, HTTPS upgrade, de-AMP, debounce, and query-parameter filtering.
  These are the reason to use Brave over plain Chromium.
- **Component updater.** It downloads the adblock filter lists, HTTPS-upgrade
  data, and other Shields resources. If it is off, those lists go stale. Do
  not set the `ComponentUpdatesEnabled` policy to `false`.
- **Brave Sync, opt-in.** Nothing connects to the sync server until you create
  or join a sync chain. No policy is needed to keep it off by default. Do not
  set `SyncDisabled`. To self-host, set `BraveSyncUrl`.

## Known limitations

- **Brave service keys.** Official Brave builds embed private keys
  (`brave_services_key`, `service_key_search`, `service_key_stt`). A fork
  does not have them; the GN asserts are relaxed so a debloated official
  build still generates. The services key is sent to `*.brave.com`, including
  the component updater (`go-updater.brave.com`) that delivers Shields lists,
  and to Sync. If Brave's servers refuse keyless requests, **adblock and
  HTTPS-upgrade lists will not update** and Sync will not work. Check this on
  the first build (watch `brave://components` update the "Brave Ad Block"
  entries). Without a key the options are to accept stale bundled lists or to
  self-host a component updater.
- **Shared profile with stock Brave** (only with `is_ko = false`). Such a
  Release build uses stock Brave's bundle id and profile directory. A Griffin
  seed saved there by stock Brave is still applied (never refreshed), and old
  prefs carry over. Use a fresh profile, or install the policy profile below,
  which sets `ChromeVariations = 2` to ignore all variations. K-O builds (the
  default here) have their own profile; see the release identity note below.
- **NTP wallpapers.** Brave's wallpaper component is not downloaded, so the
  New Tab Page uses its built-in background (gradient, solid colour or your own
  image). Sponsored images are compiled out with Brave Ads.

## GN args

| Arg                       | Default | Effect                                                                   |
| ------------------------- | ------- | ------------------------------------------------------------------------ |
| `is_brave_debloated`      | `true`  | The debloat. Set it to `false` to build stock Brave from this branch.    |
| `is_brave_origin_branded` | `false` | Unchanged. Brave Origin branding. Already removes the same feature set. |
| `is_ko`                   | `is_brave_debloated` | K-O, including its branding on macOS/Linux ([ko/docs/branding.md](../ko/docs/branding.md)). |

The arg is declared in `components/brave_debloat/buildflags/buildflags.gni`.
C++ reads it as `BUILDFLAG(IS_BRAVE_DEBLOATED)` from
`brave/components/brave_debloat/buildflags/buildflags.h`
(GN target `//brave/components/brave_debloat/buildflags`).

To override it for one build, pass `--gn is_brave_debloated:false` to
`pnpm run build`. On a branch with K-O, set `is_ko=false` to select the
debloat-only configuration.

## Build on macOS

Prerequisites are the same as for upstream Brave: see
[macOS Development Environment](https://github.com/brave/brave-browser/wiki/macOS-Development-Environment)
(Xcode, Node, pnpm, Python).

Check the Node and pnpm requirements in the selected revision's `package.json`.
Set `fork_url` to the fork's Git URL, clone into `src/brave`, and run the
build commands from there. Initialization fetches Chromium at the revision
in Brave Core's manifest, applies its patches and runs hooks. Allow disk
space for the Chromium checkout and build outputs.

```bash
mkdir -p brave-build/src
cd brave-build
git clone --branch release/stable "$fork_url" src/brave
cd src/brave
pnpm run init
pnpm run build Release
pnpm run gn check Release
pnpm test brave_unit_tests Release
pnpm test brave_browser_tests Release
```

`pnpm run build` without `Release` makes a component build. Its channel is
`development`, so its bundle id is `com.ko.browser.development` for K-O
(`com.brave.Browser.development` with `is_ko = false`).

**Release identity.** With `is_ko` (on by default here, since it follows
`is_brave_debloated`) a macOS or Linux build is K-O: `K-O.app`, bundle id
`com.ko.browser` (GN arg `ko_bundle_id`), profile
`~/Library/Application Support/K-O/Browser`, Keychain item `K-O Safe Storage`.
It can run next to stock Brave on the same macOS user. See
[ko/docs/branding.md](../ko/docs/branding.md). With `is_ko = false`, a Release
build uses stock Brave's bundle id `com.brave.Browser` and profile
`~/Library/Application Support/BraveSoftware/Brave-Browser`; don't run that next
to stock Brave. An unsigned build needs a Gatekeeper override the first time it
opens.

## Runtime policies (defence in depth)

`macos/com.brave.Browser.debloat.mobileconfig` is a configuration profile with
payload type `com.brave.Browser`. It locks the same features off at runtime. It
also works on **stock Brave**.

Install it:

```bash
debloat/macos/apply-policies.sh               # validate with plutil -lint, then open
debloat/macos/apply-policies.sh --no-open     # validate only
debloat/macos/apply-policies.sh --bundle-id com.brave.Browser.beta
debloat/macos/apply-policies.sh --ko          # K-O: keeps AI chat (the K-O Assistant) on
```

The script registers the profile with macOS but does not install it. To
install it, open System Settings > Privacy & Security > Profiles (on newer
macOS: General > Device Management) and approve it there. Then relaunch Brave
and check `brave://policy`. The script doesn't write
`/Library/Managed Preferences` by hand, because that isn't reliable: macOS
manages that directory from installed profiles.

Policies in the profile:

- **Brave policies.** Each one is defined under
  `components/policy/resources/templates/policy_definitions/BraveSoftware/`:
  `BraveRewardsDisabled`, `BraveWalletDisabled`, `BraveVPNDisabled`,
  `BraveAIChatEnabled`, `BraveLocalAIEnabled`, `BraveNewsDisabled`,
  `BraveTalkDisabled`, `TorDisabled`, `BravePlaylistEnabled`,
  `BraveSpeedreaderEnabled`, `BraveWaybackMachineEnabled`,
  `BraveWebDiscoveryEnabled`, `EmailAliasesEnabled`, `PsstEnabled`,
  `BraveP3AEnabled`, `BraveStatsPingEnabled`.
- **`ChromeVariations = 2`**: disables all field trials, including any stored
  Griffin seed.
- **Chromium policies.** Verify these against the Chromium revision selected
  by the build:
  `MetricsReportingEnabled`, `UrlKeyedAnonymizedDataCollectionEnabled`,
  `PromotionsEnabled`, `FeedbackSurveysEnabled`.

On the debloated build, most Brave policies are mapped only when their feature
is compiled in (`browser/policy/brave_simple_policy_map.h`). For removed
features, `brave://policy` shows those policies as unknown or ignored. That is
expected and harmless.

These Shields policies are left out on purpose: `DefaultBrave*Setting`,
`BraveDeAmpEnabled`, `BraveDebouncingEnabled`,
`BraveTrackingQueryParametersFilteringEnabled`,
`BraveGlobalPrivacyControlEnabled`. They would lock settings that you sometimes
need to relax on broken sites. Add them to the profile if you want them locked.

## Update the stable baseline

Start from a clean customization branch. Resolve the latest published stable
tag from Brave Browser, then merge the matching Brave Core commit. Brave Core's
manifest supplies the compatible Chromium revision for the entire build.

```bash
git remote add upstream https://github.com/brave/brave-core.git
stable_tag=$(gh api repos/brave/brave-browser/releases/latest --jq .tag_name)
git fetch --no-tags upstream "refs/tags/$stable_tag"
stable_commit=$(git rev-parse 'FETCH_HEAD^{commit}')
previous_base=$(git merge-base HEAD "$stable_commit")
git merge "$stable_commit"
pnpm run sync
```

Add the `upstream` remote once per checkout. Run the macOS build and tests
above against the merged revision. Review the upstream changes for the
following debloat adjustments.

- New features that Brave Origin turns off but this fork does not yet:
  `git grep -n '!is_brave_origin_branded' -- '*.gn' '*.gni' | grep -v is_brave_debloated`
- New C++ guards: `git grep -n 'IS_BRAVE_ORIGIN_BRANDED'`. Add
  `IS_BRAVE_DEBLOATED` next to them where it applies.
- New policies: `git diff "$previous_base" "$stable_commit" -- components/policy/resources/templates/policy_definitions/BraveSoftware/`.
  Add policies that apply to the debloat profile.
