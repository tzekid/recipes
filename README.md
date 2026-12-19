# Buttercup

[Choose dinner](https://recipes.plosca.ru/) · [Compare five designs](https://recipes.plosca.ru/compare/) · [Read the decisions](https://recipes.plosca.ru/guide/)

Four favourite meals, written for a phone beside the stove. Pick a meal, change the ingredients, check off what you have and cook from the full method or one large step at a time. Two timers can run together.

The half-pan and whole-pan buttons change the nutrition estimate. The quantities always make a whole pan. Each combination has a direct URL, including [menemen with five eggs](https://recipes.plosca.ru/menemen-5.html) and the chili with Mexican tuna.

Buttercup is the default for the menu and all four recipes. The Designs link below each page opens the five-way comparison with the same ingredients and portion selected. Use A through E to switch and the link below the food to return to a single design. On iPhone or iPad, open a favourite menu in Safari, use Share → Add to Home Screen, leave Open as Web App on and tap Add. Each design has its own icon and launch menu. Opening new pages requires a connection.

## Build locally

Use [Safe C 0.5.14](https://github.com/safe-c-project/safe-c/releases/tag/safe-c-v0.5.14), Make and Python 3 for the local server. Unpack the matching release and put its bin directory on PATH, or pass the compiler path directly.

```sh
make serve SAFECC=/path/to/bin/safecc
```

Open [the menu](http://127.0.0.1:7357/), [comparison](http://127.0.0.1:7357/compare/) or [guide](http://127.0.0.1:7357/guide/). Run `make` after edits. Use `make clean all` for a fresh build.

The compiler checks and builds one C translation unit. It writes complete HTML under `build/site/`. No application server, package manager or external assets are needed to serve that directory at the root of a domain.

- [menu.h](src/menu.h) holds the variations, reference labels and portion arithmetic.
- [method.h](src/method.h) contains the ingredient lists, instructions and check times.
- [render.c](src/render.c) writes both the standalone pages and their comparison versions. It also creates a standalone web app manifest for each design. The original night and hotline paths remain available as aliases.
- [guide.html](src/guide.html) explains the choices. Its nutrition table comes from the same data as the recipes.
- [static](static/) contains the styles, icons, locally served fonts and photos. The small browser script handles cooking, timers and per-tab state. No data leaves the tab for storage.

The photographs are generated examples. To replace a shot, use the same square WebP filenames in [static/img](static/img), 960 pixels for the large image and 440 pixels for the one ending in `-440.webp`. The round plate crop works best when food is centred. The images show the combination. Serving sizes vary.

## Verify the cooking journey

Only browser tests need Node.js and [Playwright](https://playwright.dev/). With the test dependency in a separate directory, run the journey against a temporary local server.

```sh
tools=$(mktemp -d)
npm install --prefix "$tools" playwright@1.61.1
"$tools/node_modules/.bin/playwright" install webkit chromium firefox
NODE_PATH="$tools/node_modules" make test
```

For a release, run `URL=https://recipes.plosca.ru NODE_PATH="$tools/node_modules" node tests/journey.cjs`. The tests cover all four meals, nutrition, changes across designs, the checklist, JavaScript disabled, cooking steps, simultaneous timers, pause, reload and expiry. Playwright advances the clock. A real device is still needed to check the chime and screen wake behaviour. Background tabs can suspend sound.

## Publish

[The Caddy site](deploy/recipes.caddy) serves a directory called `current`. Install that configuration once on the target host. [publish.sh](deploy/publish.sh) expects an SSH host with a writable site root and standard Linux tools. Run `./deploy/publish.sh HOST` on a clean, committed master branch with safecc on PATH. It builds locally, transfers the result into a new release directory, then swaps a symlink. Subsequent content updates need no server reload. To roll back, point the symlink at the previous directory.

## License

[MIT](LICENSE). The five vendored Latin web fonts from Google Fonts retain their [individual SIL Open Font Licenses](static/fonts).
